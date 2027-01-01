# Module Harness và Skill

## Thành phần

| Lớp | Nhiệm vụ |
|---|---|
| `SkillLoader` | Đọc `skills/*.md`, chọn skill theo từ khóa (khớp nguyên từ), tạo phần system prompt |
| `HarnessRunner` | Với mỗi task: setup môi trường, chạy agent, chấm, ghi trajectory |
| `Environment` | `NativeEnvironment` chạy tại thư mục hiện tại, `SandboxEnvironment` tạo thư mục riêng cho mỗi task |
| `Evaluator` | `KeywordEvaluator`, `FunctionalEvaluator`, `VLMEvaluator` |
| `Trajectory` | Lưu từng bước, token, thời gian ra `trajectory_<task_id>.json` |

`SandboxEnvironment` chỉ đổi thư mục làm việc, không phải sandbox bảo mật: lệnh shell vẫn truy cập được phần còn lại của máy.

## Class diagram

```mermaid
classDiagram
    class AgentRunner {
        <<abstract>>
        +set_step_hook(hook)
        +run(system_prompt, instruction, max_steps) AgentResult
    }
    class LLMClient {
        <<abstract>>
        +chat(messages, tools) LLMResponse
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
    Environment <|-- NativeEnvironment
    Environment <|-- SandboxEnvironment
    Evaluator <|-- KeywordEvaluator
    Evaluator <|-- FunctionalEvaluator
    Evaluator <|-- VLMEvaluator
    HarnessRunner --> AgentRunner
    HarnessRunner --> Environment
    HarnessRunner --> SkillLoader
    HarnessRunner ..> Trajectory
    HarnessRunner ..> Evaluator
    VLMEvaluator --> LLMClient
```

## Sequence diagram: chạy batch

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

- Strategy: ba evaluator dùng chung `evaluate()`.
- Factory: `make_evaluator(eval_type, judge)`.
- Decorator: `RequiredToolsEvaluator` bọc một evaluator khác để thêm điều kiện gọi tool.
- Observer/Hook: `HarnessRunner` gắn `Trajectory::add_step` vào `AgentRunner`, nên agent không biết harness.

## eval_type trong tasks.json

| eval_type | eval_script |
|---|---|
| `keyword` | Các từ khóa cách nhau bởi dấu phẩy, câu trả lời phải chứa đủ |
| `functional` | Lệnh bash, đạt khi exit code bằng 0 |
| `vlm` | Tiêu chí chấm. Có ảnh thì dòng đầu là `image:<file>`, tiêu chí ở dòng sau. Đạt khi score từ 0.7 |

Với mọi `eval_type`, dòng đầu của `eval_script` có thể là `require_tools: a, b`. Khi đó task chỉ đạt nếu agent đã gọi đủ các tool này. Chỉ kiểm tra tool được gọi, không kiểm tra lần gọi đó thành công.

## Kỹ thuật C++ trong module

- C++17: `std::filesystem`, `std::optional`, `std::unique_ptr`
- C++20: `std::ranges` (sort, transform, count_if), `starts_with`, `std::bind_front`
- C++23: `std::expected` (VLMEvaluator)
- C++26: `= delete("lý do")` (SkillLoader)
