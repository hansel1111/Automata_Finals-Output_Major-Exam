#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

struct Transition {
    int from;
    char symbol; // '\0' represents epsilon
    int to;
};

struct Fragment {
    int start;
    int accept;
};

class NFA {
public:
    int addState() {
        return stateCount++;
    }

    void addTransition(int from, char symbol, int to) {
        transitions.push_back({from, symbol, to});
    }

    void print(int start, int accept) const {
        std::cout << "\nStates: ";
        for (int i = 0; i < stateCount; ++i) {
            std::cout << i << (i + 1 == stateCount ? '\n' : ' ');
        }

        std::cout << "Start state: " << start << '\n';
        std::cout << "Accept state: " << accept << "\nTransitions:\n";

        for (const auto& t : transitions) {
            std::cout << "  " << t.from << " --"
                      << (t.symbol == '\0' ? "eps" : std::string(1, t.symbol))
                      << "--> " << t.to << '\n';
        }
    }

    bool accepts(const std::string& text, int start, int accept) const {
        std::set<int> current = epsilonClosure({start});

        for (char ch : text) {
            std::set<int> next;

            for (int state : current) {
                for (const auto& t : transitions) {
                    if (t.from == state && t.symbol == ch) {
                        next.insert(t.to);
                    }
                }
            }

            current = epsilonClosure(next);
        }

        return current.count(accept) > 0;
    }

    int stateCount = 0;
    std::vector<Transition> transitions;

private:
    std::set<int> epsilonClosure(const std::set<int>& initial) const {
        std::set<int> result = initial;
        std::vector<int> pending(initial.begin(), initial.end());

        while (!pending.empty()) {
            int state = pending.back();
            pending.pop_back();

            for (const auto& t : transitions) {
                if (t.from == state && t.symbol == '\0' &&
                    result.insert(t.to).second) {
                    pending.push_back(t.to);
                }
            }
        }

        return result;
    }
};

class Parser {
public:
    explicit Parser(const std::string& regex) : input(regex) {}

    Fragment parse() {
        Fragment result = parseExpression();

        if (pos != input.size()) {
            throw std::runtime_error("Unexpected character in expression.");
        }

        return result;
    }

    NFA nfa;

private:
    const std::string& input;
    std::size_t pos = 0;

    char peek() const {
        return pos < input.size() ? input[pos] : '\0';
    }

    Fragment parseExpression() {
        Fragment left = parseConcatenation();

        while (peek() == '|') {
            ++pos;
            Fragment right = parseConcatenation();

            int start = nfa.addState();
            int accept = nfa.addState();

            nfa.addTransition(start, '\0', left.start);
            nfa.addTransition(start, '\0', right.start);
            nfa.addTransition(left.accept, '\0', accept);
            nfa.addTransition(right.accept, '\0', accept);

            left = {start, accept};
        }

        return left;
    }

    Fragment parseConcatenation() {
        Fragment left = parseRepeat();

        // Support both explicit '+' and ordinary juxtaposition (e.g. ab, a(b|c)*)
        while (true) {
            char c = peek();

            if (c == '+') {
                // Explicit concatenation operator
                ++pos;
                Fragment right = parseRepeat();
                nfa.addTransition(left.accept, '\0', right.start);
                left.accept = right.accept;
            } else if (c != '\0' && c != ')' && c != '|' && c != '*') {
                // Juxtaposition: another atom / parenthesized expression follows
                Fragment right = parseRepeat();
                nfa.addTransition(left.accept, '\0', right.start);
                left.accept = right.accept;
            } else {
                break;
            }
        }

        return left;
    }

    Fragment parseRepeat() {
        Fragment fragment = parseAtom();

        while (peek() == '*') {
            ++pos;
            int start = nfa.addState();
            int accept = nfa.addState();

            nfa.addTransition(start, '\0', fragment.start);
            nfa.addTransition(start, '\0', accept);
            nfa.addTransition(fragment.accept, '\0', fragment.start);
            nfa.addTransition(fragment.accept, '\0', accept);

            fragment = {start, accept};
        }

        return fragment;
    }

    Fragment parseAtom() {
        if (peek() == '(') {
            ++pos;
            Fragment fragment = parseExpression();

            if (peek() != ')') {
                throw std::runtime_error("Missing closing parenthesis.");
            }

            ++pos;
            return fragment;
        }

        char symbol = peek();
        if (symbol == '\0' || symbol == ')' || symbol == '|' ||
            symbol == '*' || symbol == '+') {
            throw std::runtime_error("Expected a literal or parenthesized expression.");
        }

        ++pos;
        int start = nfa.addState();
        int accept = nfa.addState();
        nfa.addTransition(start, symbol, accept);

        return {start, accept};
    }
};

int main() {
    std::string regex;
    std::cout << "Enter a regular expression: ";

    if (!std::getline(std::cin, regex)) {
        return 0;
    }

    try {
        Parser parser(regex);
        Fragment automaton = parser.parse();

        parser.nfa.print(automaton.start, automaton.accept);

        std::cout << "\nEnter strings to test (:quit to exit):\n";
        std::string input;

        while (true) {
            std::cout << "> ";

            if (!std::getline(std::cin, input) || input == ":quit") {
                break;
            }

            std::cout << (parser.nfa.accepts(
                              input, automaton.start, automaton.accept)
                              ? "Accepted\n"
                              : "Rejected\n");
        }
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}