#pragma once
#include <string>
#include <deque>

// Only document changes are recorded. A drag commits once on release.
class EditorHistory {
public:
    struct State {
        std::string json;
        int selection;
    };
    void reset() { states.clear(); index=0; }
    void record(const std::string& json, int selection) {
        if (!states.empty() && states[index].json==json) {
            states[index].selection=selection;
            return;
        }
        while (states.size()>index+1) states.pop_back();
        State s = {json, selection};
        states.push_back(s);
        if (states.size()>65) states.pop_front();
        index=states.size()-1;
    }
    const State* step(bool redo) {
        if (states.empty() || (redo ? index+1==states.size() : index==0)) return nullptr;
        if (redo) ++index; else --index;
        return &states[index];
    }
private:
    size_t index=0;
    std::deque<State> states;
};
