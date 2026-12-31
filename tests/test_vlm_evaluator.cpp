#include "harness/evaluator_factory.h"
#include "harness/vlm_evaluator.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {

class FakeJudge : public LLMClient {
public:
    std::string reply;
    std::vector<Message> received;

    LLMResponse chat(const std::vector<Message>& messages, const std::vector<ToolSpec>&) override {
        received = messages;
        LLMResponse response;
        response.content = reply;
        return response;
    }
};

int report(const std::string& label, bool passed) {
    std::cout << (passed ? "PASS " : "FAIL ") << label << '\n';
    return passed ? 0 : 1;
}

bool judged_as_passed(FakeJudge& judge, const Task& task, const std::string& reply) {
    judge.reply = reply;
    const VLMEvaluator evaluator(judge);
    return evaluator.evaluate(task, AgentResult{}).passed;
}

bool factory_rejects_missing_judge() {
    try {
        make_evaluator("vlm");
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

}

int main() {
    try {
        FakeJudge judge;
        Task task;
        task.instruction = "Say hello";
        task.eval_script = "The answer is a greeting";

        int failed = 0;
        failed += report("high score passes", judged_as_passed(judge, task, "{\"score\": 0.9, \"reason\": \"ok\"}"));
        failed += report("low score fails", !judged_as_passed(judge, task, "{\"score\": 0.2}"));
        failed += report("think and code fence", judged_as_passed(judge, task, "<think>{x}</think>```json\n{\"score\": 1}\n```"));
        failed += report("plain text fails", !judged_as_passed(judge, task, "looks good"));
        failed += report("score out of range fails", !judged_as_passed(judge, task, "{\"score\": 8}"));

        const std::string image_file = "vlm_test_image.bin";
        std::ofstream(image_file, std::ios::binary) << "abcd";
        task.eval_script = "image:" + image_file + "\nThe image shows letters";
        const bool image_passed = judged_as_passed(judge, task, "{\"score\": 1}");
        const bool image_sent = judge.received.size() == 2 && judge.received[1].images.size() == 1
                                && judge.received[1].images[0] == "YWJjZA==";
        failed += report("image sent as base64", image_passed && image_sent);
        std::filesystem::remove(image_file);
        failed += report("missing image fails", !judged_as_passed(judge, task, "{\"score\": 1}"));
        failed += report("factory needs judge", factory_rejects_missing_judge());

        std::cout << "failed " << failed << '\n';
        return failed == 0 ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
