# AI Agent bằng C++

Đồ án Lập trình hướng đối tượng: agent kiểu ReAct gọi LLM qua API tương thích OpenAI, dùng tool, skill và được đánh giá bằng harness.

## Yêu cầu

- Windows, MSYS2 cài tại `C:\msys64` (evaluator `functional` gọi `C:\msys64\usr\bin\bash.exe`)
- g++ có hỗ trợ C++26, CMake từ 3.30, Ninja
- libcurl, SQLite3, nlohmann/json

Cài trong terminal **MSYS2 UCRT64**:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-curl mingw-w64-ucrt-x86_64-sqlite3 mingw-w64-ucrt-x86_64-nlohmann-json
```

Thêm `C:\msys64\ucrt64\bin` vào biến môi trường PATH.

## Build

Chạy trong PowerShell tại thư mục gốc của dự án:

```powershell
cmake -S . -B build -G Ninja
cmake --build build
```

## Cấu hình LLM

1. Mở [notebook Colab](https://colab.research.google.com/drive/1q_XnxhFQyHhoqqW74Ieg5u8rmoeLwHsm?usp=sharing), chọn runtime T4 GPU.
2. Thêm Colab Secrets `ngrok-api-key` (authtoken của ngrok) và `ngrok-domain`.
3. Chạy các cell đến khi tunnel báo thành công, lấy key bằng `strata launch --show-key`.
4. Đặt biến môi trường:

```powershell
$env:LLM_BASE_URL = "https://<ngrok-domain>/v1"
$env:LLM_API_KEY = "<key>"
$env:LLM_MODEL = "<tên model server đang chạy>"
```

| Biến | Bắt buộc | Ghi chú |
|---|---|---|
| `LLM_BASE_URL` | Có | Kết thúc bằng `/v1` |
| `LLM_API_KEY` | Có | Không ghi vào file trong repo |
| `LLM_MODEL` | Có | Ví dụ `qwen4-35b-a3b-compact` |
| `LLM_TEMPERATURE` | Không | Mặc định 0.2 |
| `LLM_MAX_TOKENS` | Không | Mặc định 1024 |

## Chạy

Một yêu cầu đơn lẻ:

```powershell
.\build\agent.exe "Calculate 47 * 89"
```

Benchmark (chạy tại thư mục gốc):

```powershell
.\build\run_eval.exe
.\build\run_eval.exe task_001 task_005
.\build\run_eval.exe --no-skills
```

Kết quả nằm ở `trajectories/with_skills/` hoặc `trajectories/no_skills/`, gồm `results.json` và `trajectory_<task_id>.json`. Khi chỉ chạy một số task, kết quả nằm trong thư mục con `partial/` để không ghi đè kết quả đầy đủ. Mỗi task chạy trong `trajectories/sandbox/<task_id>/`. Đây chỉ là thư mục làm việc riêng, không phải sandbox bảo mật.

## Test

Các test dưới đây không cần LLM server. Chạy tại thư mục gốc:

```powershell
.\build\test_agent.exe
.\build\test_tools.exe
.\build\test_runner.exe
.\build\test_vlm_evaluator.exe
.\build\test_harness_checks.exe
```

## Tool hiện có

`read_file`, `write_file`, `list_directory`, `calculator`, `get_time`, `system_info`, `memory_save`, `memory_search`, `exec`, `web_search`.

- `exec` chạy lệnh trên máy thật. `run_eval` chặn tool này, còn `agent` thì cho phép.
- `web_search` dùng DuckDuckGo. Đặt biến `SEARXNG_URL` nếu muốn dùng SearXNG.

## Cấu trúc

| Thư mục | Nội dung |
|---|---|
| `src/core/` | Interface và kiểu dữ liệu dùng chung |
| `src/agent/` | `AgentLoop`, `LoopDetector`, `calculator`, `get_time` |
| `src/client/` | `OllamaClient` |
| `src/tools/` | `ToolRegistry`, tool file, memory, exec, web search, `system_info` |
| `src/harness/` | `HarnessRunner`, evaluator, trajectory, skill |
| `skills/` | Skill dạng markdown, dòng đầu là `keywords:` |
| `benchmark/` | `tasks.json`, `run_eval.cpp` |
| `tests/` | Chương trình test |
| `docs/` | [Kiến trúc và sơ đồ](docs/architecture.md), [agent](docs/agent.md), [harness](docs/harness.md) |
