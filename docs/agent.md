# Lõi agent

## Thành phần
- `OllamaClient` (kế thừa `LLMClient`): gọi `/chat/completions` kiểu OpenAI bằng libcurl, hỗ trợ tool calling và ảnh base64.
- `AgentLoop` (kế thừa `AgentRunner`): vòng lặp ReAct.
- `LoopDetector`: phát hiện lặp lại (cảnh báo 3, dừng 5) và ping-pong (cảnh báo 4, dừng 6).
- Tool: `calculator`, `get_time`.

## Design pattern: Template Method
`run()` định nghĩa khung vòng lặp. Hai bước `observe()` và `act()` là hàm `virtual`, lớp con có thể thay đổi mà không sửa khung.

## Xử lý lỗi
- Timeout, không kết nối được, HTTP >= 400, phản hồi sai định dạng: ném exception.
- Tool lỗi hoặc tham số sai JSON: trả lỗi về cho model để nó tự sửa.

## Sơ đồ một lần agent chạy
```mermaid
sequenceDiagram
    participant M as main
    participant A as AgentLoop
    participant C as OllamaClient
    participant R as ToolRegistry
    participant D as LoopDetector
    M->>A: run(system_prompt, instruction, max_steps)
    loop tối đa max_steps lượt
        A->>C: chat(history, specs)
        C-->>A: LLMResponse
        alt không có tool call
            A-->>M: final_answer
        else có tool call
            loop mỗi tool call
                A->>R: run(call)
                R-->>A: ToolResult
                A->>A: ghi Step, gọi hook
                A->>D: check(call)
                D-->>A: Ok / Warning / Critical
                opt Critical
                    A-->>M: loop_detected
                end
            end
        end
    end
    A-->>M: hit_max_steps
```

## Khó khăn
Gemini trả HTTP 400 vì thiếu `thought_signature` khi gửi lại tool call. Cách xử lý: client lưu `extra_content` theo id của tool call và gửi kèm lại.

## Kỹ thuật C++
- `std::variant` + `std::visit`: mỗi lượt, `Action` là `FinalAnswer` hoặc `CallTools`. `std::visit` chọn đúng hàm `handle()`, và trình biên dịch báo lỗi nếu thiếu một trường hợp.
- Concepts (C++20): `ToolType` yêu cầu kiểu phải kế thừa `Tool` và tạo được không cần tham số. `add_tools<...>()` chỉ nhận các kiểu thỏa điều kiện này.
- `std::expected` (C++23): bộ phân tích của `calculator` trả về giá trị hoặc thông báo lỗi, không cần ném exception.