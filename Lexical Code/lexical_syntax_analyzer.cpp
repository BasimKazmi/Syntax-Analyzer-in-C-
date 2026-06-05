#include <iostream>
#include <vector>
#include <string>
#include <stack>
#include <map>
#include <iomanip>
#include <cctype>

using namespace std;

// --- Parser Global Variables ---
vector<string> tokens;
int current_token_index = 0;
bool syntax_error = false;

// --- Parser Function Prototypes ---
void S();
void E();
void EPrime();
void T();
void TPrime();
void F();
void match(string expected);


// ==============================================
//    FROM ASSIGNMENT 1: LEXICAL ANALYZER (DFA)
// ==============================================

enum InputType {
    LETTER = 0,
    EXPONENT = 1,
    DIGIT = 2,
    UNDERSCORE = 3,
    DOT = 4,
    SIGN = 5,
    OPERATOR = 6,
    DELIMITER = 7,
    WS = 8,
    OTHER = 9
};

enum State {
    START = 0,
    ID = 1,
    INT = 2,
    DOT_WAIT = 3,
    FLOAT = 4,
    EXP_WAIT = 5,
    EXP_SIGN = 6,
    OP = 7,
    DELIM = 8,
    DEAD = 9
};


int transitionTable[10][10] = {
//  LET,  EXP,      DIG,   UND,   DOT,      SGN,      OPR,   DELIM, WS,    OTH
    {ID,   ID,       INT,   ID,    DOT_WAIT, OP,       OP,    DELIM, START, DEAD}, // 0: START
    {ID,   ID,       ID,    ID,    START,    START,    START, START, START, DEAD}, // 1: ID
    {START,EXP_WAIT, INT,   START, FLOAT,    START,    START, START, START, DEAD}, // 2: INT
    {DEAD, DEAD,     FLOAT, DEAD,  DEAD,     DEAD,     DEAD,  DEAD,  DEAD,  DEAD}, // 3: DOT_WAIT
    {START,EXP_WAIT, FLOAT, START, START,    START,    START, START, START, DEAD}, // 4: FLOAT
    {DEAD, DEAD,     FLOAT, DEAD,  DEAD,     EXP_SIGN, DEAD,  DEAD,  DEAD,  DEAD}, // 5: EXP_WAIT
    {DEAD, DEAD,     FLOAT, DEAD,  DEAD,     DEAD,     DEAD,  DEAD,  DEAD,  DEAD}, // 6: EXP_SIGN
    {START,START,    START, START, START,    START,    START, START, START, DEAD}, // 7: OP
    {START,START,    START, START, START,    START,    START, START, START, DEAD}, // 8: DELIM
    {DEAD, DEAD,     DEAD,  DEAD,  DEAD,     DEAD,     DEAD,  DEAD,  DEAD,  DEAD}  // 9: DEAD
};

InputType getInputType(char ch) {
    if (ch == 'e' || ch == 'E') return EXPONENT;
    if (isalpha(ch)) return LETTER;
    if (isdigit(ch)) return DIGIT;
    if (ch == '_') return UNDERSCORE;
    if (ch == '.') return DOT;
    if (ch == '+' || ch == '-') return SIGN;
    if (ch == '*' || ch == '/' || ch == '=') return OPERATOR;
    // Added '$' to delimiters so the parser can detect the end-of-input marker
    if (ch == ';' || ch == ',' || ch == '(' || ch == ')' || ch == '{' || ch == '}' || ch == '$') return DELIMITER;
    if (isspace(ch)) return WS;
    return OTHER;
}

vector<string> tokenize(const string& input) {
    vector<string> result;
    int i = 0;
    
    while (i < input.length()) {
        if (isspace(input[i])) {
            i++;
            continue;
        }

        State currentState = START;
        string token = "";

        while (i < input.length()) {
            char ch = input[i];
            InputType type = getInputType(ch);
            State nextState = (State)transitionTable[currentState][type];

            if (nextState == DEAD) {
                cout << "Lexical Error at: " << ch << "\n";
                i++;
                break;
            }

            if (nextState == START) {
                break; // Token boundary reached
            }

            token += ch;
            currentState = nextState;
            i++;
        }

        if (!token.empty()) {
          
            if (currentState == ID) {
                result.push_back("id");
            } else if (currentState == INT || currentState == FLOAT) {
                result.push_back("num");
            } else if (currentState == OP || currentState == DELIM) {
                result.push_back(token); // e.g. "=", "+", "(", "$"
            }
        }
    }
    return result;
}


// ==========================================
//    OPTION 1: RECURSIVE DESCENT PARSER
// ==========================================

void match(string expected) {
    if (current_token_index < tokens.size() && tokens[current_token_index] == expected) {
        current_token_index++;
    } else {
        syntax_error = true;
    }
}

void S() {
    if (syntax_error) return;
    if (current_token_index < tokens.size() && tokens[current_token_index] == "id") {
        match("id");
        match("=");
        E();
    } else {
        syntax_error = true;
    }
}

void E() {
    if (syntax_error) return;
    T();
    EPrime();
}

void EPrime() {
    if (syntax_error) return;
    if (current_token_index < tokens.size()) {
        if (tokens[current_token_index] == "+") {
            match("+"); T(); EPrime();
        } else if (tokens[current_token_index] == "-") {
            match("-"); T(); EPrime();
        }
        // epsilon 
    }
}

void T() {
    if (syntax_error) return;
    F();
    TPrime();
}

void TPrime() {
    if (syntax_error) return;
    if (current_token_index < tokens.size()) {
        if (tokens[current_token_index] == "*") {
            match("*"); F(); TPrime();
        } else if (tokens[current_token_index] == "/") {
            match("/"); F(); TPrime();
        }
        // epsilon 
    }
}

void F() {
    if (syntax_error) return;
    if (current_token_index < tokens.size()) {
        if (tokens[current_token_index] == "(") {
            match("("); E(); match(")");
        } else if (tokens[current_token_index] == "id") {
            match("id");
        } else if (tokens[current_token_index] == "num") {
            match("num");
        } else {
            syntax_error = true;
        }
    } else {
        syntax_error = true;
    }
}

void runRecursiveParser() {
    string input;
    cout << "\nEnter input terminated with $ (e.g., id=id+num$ or x=y+5.5$): \n> ";
    cin.ignore();
    getline(cin, input);
    
    tokens = tokenize(input);
    current_token_index = 0;
    syntax_error = false;
    
    // Print lexer output to verify it works correctly
    cout << "\nTokens Generated by DFA Lexer: ";
    for(const auto& t : tokens) cout << "[" << t << "] ";
    cout << "\n\n";

    S();
    
    if (current_token_index < tokens.size() && tokens[current_token_index] == "$") {
        match("$");
    } else {
        syntax_error = true;
    }

    if (!syntax_error && current_token_index == tokens.size()) {
        cout << "String Accepted\n";
    } else {
        cout << "Syntax Error\nString Rejected\n";
    }
}


// ==========================================
//    OPTION 2: NON-RECURSIVE LL(1) PARSER
// ==========================================

void runNonRecursiveParser() {
    string input;
    cout << "\nEnter input terminated with $ (e.g., id=id+num$ or x=y+5.5$): \n> ";
    cin.ignore();
    getline(cin, input);
    
    vector<string> buffer = tokenize(input);
    
    // Print lexer output to verify
    cout << "\nTokens Generated by DFA Lexer: ";
    for(const auto& t : buffer) cout << "[" << t << "] ";
    cout << "\n";

   
    map<pair<string, string>, vector<string>> table;
    
    table[{"S", "id"}] = {"id", "=", "E"};
    table[{"E", "id"}] = {"T", "E'"};
    table[{"E", "("}] = {"T", "E'"};
    table[{"E", "num"}] = {"T", "E'"};
    
    table[{"E'", "+"}] = {"+", "T", "E'"};
    table[{"E'", "-"}] = {"-", "T", "E'"};
    table[{"E'", ")"}] = {"epsilon"};
    table[{"E'", "$"}] = {"epsilon"};
    
    table[{"T", "id"}] = {"F", "T'"};
    table[{"T", "("}] = {"F", "T'"};
    table[{"T", "num"}] = {"F", "T'"};
    
    table[{"T'", "+"}] = {"epsilon"};
    table[{"T'", "-"}] = {"epsilon"};
    table[{"T'", "*"}] = {"*", "F", "T'"};
    table[{"T'", "/"}] = {"/", "F", "T'"};
    table[{"T'", ")"}] = {"epsilon"};
    table[{"T'", "$"}] = {"epsilon"};
    
    table[{"F", "id"}] = {"id"};
    table[{"F", "("}] = {"(", "E", ")"};
    table[{"F", "num"}] = {"num"};

    stack<string> st;
    st.push("$");
    st.push("S");
    
    int buf_idx = 0;
    
    cout << "\n" << left << setw(30) << "Stack" << setw(30) << "Remaining Input" << "Action" << "\n";
    cout << string(80, '-') << "\n";

    bool accepted = false;
    bool error = false;

    while (!st.empty()) {
        string stack_str = "";
        stack<string> temp = st;
        vector<string> temp_vec;
        while(!temp.empty()) { temp_vec.push_back(temp.top()); temp.pop(); }
        for(int j = temp_vec.size()-1; j >= 0; j--) stack_str += temp_vec[j] + " ";
        
        string buf_str = "";
        for (int j = buf_idx; j < buffer.size(); j++) buf_str += buffer[j] + " ";
        
        cout << left << setw(30) << stack_str << setw(30) << buf_str;

        string top = st.top();
        string current_input = buffer[buf_idx];

        if (top == "$" && current_input == "$") {
            cout << "Accept\n";
            accepted = true;
            break;
        } else if (top == current_input) {
            cout << "Match " << current_input << "\n";
            st.pop();
            buf_idx++;
        } else if (table.find({top, current_input}) != table.end()) {
            vector<string> production = table[{top, current_input}];
            cout << top << " -> ";
            for(const auto& s : production) cout << s << " ";
            cout << "\n";
            
            st.pop();
            if (production[0] != "epsilon") {
                for (int j = production.size() - 1; j >= 0; j--) {
                    st.push(production[j]);
                }
            }
        } else {
            cout << "Error\n";
            error = true;
            break;
        }
    }

    if (accepted && !error) {
        cout << "\nString Accepted\n";
    } else {
        cout << "\nSyntax Error\nString Rejected\n";
    }
}



int main() {
    int choice;
    do {
        cout << "\n--- Parser Menu ---\n";
        cout << "1. Parse using Recursive Predictive Parser\n";
        cout << "2. Parse using Non-Recursive LL(1) Parser\n";
        cout << "3. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        switch(choice) {
            case 1:
                runRecursiveParser();
                break;
            case 2:
                runNonRecursiveParser();
                break;
            case 3:
                cout << "Exiting...\n";
                break;
            default:
                cout << "Invalid choice!\n";
        }
    } while (choice != 3);

    return 0;
}