#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <stack>
#include <map>
#include <iomanip>

using namespace std;

// Global variables for Recursive Descent Parser
vector<string> tokens;
int current_token_index = 0;
bool syntax_error = false;

// Function prototypes for Recursive Descent Parser
void S();
void E();
void EPrime();
void T();
void TPrime();
void F();
void match(string expected);

// Utility to tokenize input string
vector<string> tokenize(const string& str) {
    vector<string> result;
    stringstream ss(str);
    string item;
    while (ss >> item) {
        result.push_back(item);
    }
    return result;
}

// --- Option 1: Recursive Predictive Parser ---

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
        // epsilon transition (do nothing)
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
        // epsilon transition (do nothing)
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
    cout << "\nEnter tokenized input terminated with $ (e.g., id = id + num $): \n> ";
    cin.ignore();
    getline(cin, input);
    
    tokens = tokenize(input);
    current_token_index = 0;
    syntax_error = false;
    
    S();
    
    if (current_token_index < tokens.size() && tokens[current_token_index] == "$") {
        match("$");
    } else {
        syntax_error = true;
    }

    if (!syntax_error && current_token_index == tokens.size()) {
        cout << "\nString Accepted\n";
    } else {
        cout << "\nSyntax Error\nString Rejected\n";
    }
}

// --- Option 2: Non-Recursive Predictive Parser ---

void runNonRecursiveParser() {
    string input;
    cout << "\nEnter tokenized input terminated with $ (e.g., id = id + num $): \n> ";
    cin.ignore();
    getline(cin, input);
    
    vector<string> buffer = tokenize(input);
    
    // LL(1) Parsing Table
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
        // Prepare stack and buffer strings for printing
        string stack_str = "";
        stack<string> temp = st;
        vector<string> temp_vec;
        while(!temp.empty()) { temp_vec.push_back(temp.top()); temp.pop(); }
        for(int i = temp_vec.size()-1; i >= 0; i--) stack_str += temp_vec[i] + " ";
        
        string buf_str = "";
        for (int i = buf_idx; i < buffer.size(); i++) buf_str += buffer[i] + " ";
        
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
                for (int i = production.size() - 1; i >= 0; i--) {
                    st.push(production[i]);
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
        cout << "2. Parse using Non-Recursive Predictive Parser\n";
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