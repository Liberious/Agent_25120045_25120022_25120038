# Kiến trúc hệ thống

## Component diagram

```mermaid
flowchart LR
    subgraph programs["Chương trình"]
        main["agent (main.cpp)"]
        eval["run_eval"]
    end
    core["core: interface và kiểu dữ liệu"]
    agent["agent"]
    client["client"]
    tools["tools"]
    harness["harness"]
    llm[("LLM server")]
    files[("skills, tasks.json, trajectories")]
    main --> agent
    main --> client
    main --> tools
    eval --> agent
    eval --> client
    eval --> tools
    eval --> harness
    agent --> core
    agent --> tools
    client --> core
    tools --> core
    harness --> core
    client --> llm
    harness --> files
```

## Class diagram tổng quan

```mermaid
classDiagram
    LLMClient <|-- OllamaClient
    AgentRunner <|-- AgentLoop
    ToolExecutor <|-- ToolRegistry
    Tool <|-- ConcreteTools
    Environment <|-- ConcreteEnvironments
    Evaluator <|-- ConcreteEvaluators
    AgentLoop --> LLMClient
    AgentLoop --> ToolExecutor
    ToolRegistry *-- Tool
    HarnessRunner --> AgentRunner
    HarnessRunner --> Environment
    HarnessRunner ..> Evaluator
```

## Class diagram chi tiết

```mermaid
classDiagram
    class LLMClient {
        <<abstract>>
        +chat(messages, tools) LLMResponse
    }
    class OllamaClient {
        -config OllamaConfig
        +chat(messages, tools) LLMResponse
        -post(body) string
    }
    class AgentRunner {
        <<abstract>>
        +set_step_hook(hook)
        +run(system_prompt, instruction, max_steps) AgentResult
    }
    class AgentLoop {
        +run(system_prompt, instruction, max_steps) AgentResult
        #observe(history) LLMResponse
        #act(call) ToolResult
    }
    class LoopDetector {
        +check(call) LoopStatus
    }
    class ToolExecutor {
        <<abstract>>
        +specs() vector~ToolSpec~
        +run(call) ToolResult
    }
    class ToolRegistry {
        +add(tool) bool
        +allow(names)
        +deny(names)
        +specs() vector~ToolSpec~
        +run(call) ToolResult
    }
    class Registry~T~ {
        +add(item) bool
        +find(name) T
        +all() vector
    }
    class Tool {
        <<abstract>>
        +name() string
        +description() string
        +parameters() json
        +execute(arguments) ToolResult
    }
    class Environment {
        <<abstract>>
        +setup(task_id)
        +teardown()
    }
    class Evaluator {
        <<abstract>>
        +evaluate(task, result) EvalResult
    }
    class HarnessRunner {
        +set_judge(client)
        +run(task) TaskReport
        +run_batch(tasks) vector~TaskReport~
        +success_rate(reports) double
        +export_results(reports)
    }
    class SkillLoader {
        +load(directory)
        +select(task) vector~Skill~
        +build_prompt(task) string
    }
    class Trajectory {
        +add_step(step)
        +set_success(success)
        +save(directory) path
    }
    LLMClient <|-- OllamaClient
    AgentRunner <|-- AgentLoop
    ToolExecutor <|-- ToolRegistry
    Tool <|-- ReadFileTool
    Tool <|-- WriteFileTool
    Tool <|-- ListDirectoryTool
    Tool <|-- CalculatorTool
    Tool <|-- GetTimeTool
    Tool <|-- SystemInfoTool
    Tool <|-- MemorySaveTool
    Tool <|-- MemorySearchTool
    Tool <|-- ExecTool
    Tool <|-- WebSearchTool
    Environment <|-- NativeEnvironment
    Environment <|-- SandboxEnvironment
    Evaluator <|-- KeywordEvaluator
    Evaluator <|-- FunctionalEvaluator
    Evaluator <|-- VLMEvaluator
    Evaluator <|-- RequiredToolsEvaluator
    RequiredToolsEvaluator *-- Evaluator
    AgentLoop --> LLMClient
    AgentLoop --> ToolExecutor
    AgentLoop ..> LoopDetector
    ToolRegistry *-- Registry~T~
    Registry~T~ *-- Tool
    HarnessRunner --> AgentRunner
    HarnessRunner --> Environment
    HarnessRunner --> SkillLoader
    HarnessRunner --> LLMClient
    HarnessRunner ..> Trajectory
    HarnessRunner ..> Evaluator
    VLMEvaluator --> LLMClient
```

## Sequence diagram: một lần agent chạy

```mermaid
sequenceDiagram
    participant U as Người gọi
    participant S as SkillLoader
    participant A as AgentLoop
    participant C as OllamaClient
    participant L as LLM server
    participant R as ToolRegistry
    participant T as Tool
    participant D as LoopDetector
    U->>S: build_prompt(instruction)
    S-->>U: nội dung skill khớp
    U->>A: run(system_prompt, instruction, max_steps)
    loop tối đa max_steps lượt
        A->>R: specs()
        R-->>A: danh sách tool được phép
        A->>C: chat(history, specs)
        C->>L: POST /chat/completions
        L-->>C: JSON
        C-->>A: LLMResponse
        alt không có tool call
            A-->>U: AgentResult có final_answer
        else có tool call
            loop mỗi tool call
                A->>R: run(call)
                R->>T: execute(arguments)
                T-->>R: ToolResult
                R-->>A: ToolResult
                A->>A: ghi Step, gọi hook
                A->>D: check(call)
                D-->>A: Ok, Warning hoặc Critical
                opt Critical
                    A-->>U: AgentResult có loop_detected
                end
            end
        end
    end
    A-->>U: AgentResult có hit_max_steps
```

Người gọi là `HarnessRunner` khi chạy benchmark. Chương trình `agent` hiện gọi thẳng `run()` với prompt cố định, chưa dùng `SkillLoader`.

## Sequence diagram: chạy batch evaluation


```mermaid
sequenceDiagram
    participant M as run_eval
    participant H as HarnessRunner
    participant E as Environment
    participant S as SkillLoader
    participant A as AgentRunner
    participant T as Trajectory
    participant V as Evaluator
    M->>H: run_batch(tasks)
    loop mỗi task
        H->>E: setup(task_id)
        H->>A: set_step_hook(add_step)
        H->>S: build_prompt(instruction)
        S-->>H: system prompt
        H->>A: run(prompt, instruction, max_steps)
        loop mỗi bước
            A->>T: hook(step)
        end
        A-->>H: AgentResult
        H->>V: evaluate(task, result)
        V-->>H: EvalResult
        H->>E: teardown()
        H->>T: set_success, save
    end
    H-->>M: vector TaskReport
    M->>H: export_results(reports)
```

## Design pattern

| Pattern | Vị trí |
|---|---|
| Strategy | `KeywordEvaluator`, `FunctionalEvaluator`, `VLMEvaluator` dùng chung `evaluate()` |
| Template Method | `AgentLoop::run()` định khung, `observe()` và `act()` là hàm ảo |
| Registry / Factory | `ToolRegistry` quản lý tool theo tên, `make_evaluator()` tạo evaluator |
| Decorator | `RequiredToolsEvaluator` bọc evaluator khác |
| Observer / Hook | `HarnessRunner` gắn hook vào `AgentRunner` để ghi `Trajectory` |
