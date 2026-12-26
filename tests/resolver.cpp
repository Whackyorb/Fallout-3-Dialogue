#include "dialogue.h"
#include <cassert>
#include <cstring>
#include <string>

using namespace f3;

static const char* text(const Response* r) { return static_cast<const char*>(r->localized); }
int main() {
    Response last{"  Wait for me.  ", nullptr, {}};
    Response first{"  I’m ready.\n", &last, {}};
    Info root{};
    root.id = 1;
    root.type = 0x4f;
    root.first = &first;
    Info shared = root;
    shared.id = 2;
    shared.first = nullptr;
    shared.shared = &root;
    Buffer buf;
    Result state;
    auto line = [&](const Info* i) {
        return std::string(preview(i, text, "Okay", buf, state));
    };
    assert(line(&root) == "I’m ready. Wait for me.");
    assert(line(&shared) == line(&root));
    assert(state == Result::full);
    shared.flags = 2;
    assert(line(&shared) == "I’m ready. Wait for me." && state == Result::random);
    last.localized = nullptr;
    assert(line(&shared) == "Okay  [Preview unavailable]" && state == Result::missing);
    last.localized = "Wait for me.";
    shared.flags = 0;
    root.shared = &shared;
    assert(line(&shared).starts_with("Okay") && state == Result::invalid);
    root.shared = nullptr;
    last.next = &first;
    assert(line(&root).starts_with("Okay") && state == Result::invalid);
    last.next = nullptr;
    last.localized = "   ";
    assert(line(&root).starts_with("Okay") && state == Result::missing);
    last.localized = nullptr;
    assert(line(&root).starts_with("Okay") && state == Result::missing);
    std::string longReply(3000, 'a');
    last.localized = longReply.c_str();
    assert(line(&shared).starts_with("Okay") && state == Result::tooLong);
    assert(line(nullptr).starts_with("Okay") && state == Result::missing);
    assert(std::string(preview(nullptr, text, nullptr, buf, state)) == "[Preview unavailable]");
    root.type = 1;
    assert(line(&root).starts_with("Okay") && state == Result::invalid);
    root.type = 0x4f;
    root.formFlags = 0x40;
    assert(line(&root).starts_with("Okay") && state == Result::invalid);
}
