#include <stdio.h>
#include <string.h>
#include <ctype.h>

const char *punctuations[] = {".", ",", ";", ":", "?", "!", "\"", "'", "\\", "#"};
const char *parentheses[] = {"(", ")", "{", "}", "[", "]"};
const char *operands[] = {"+", "-", "*", "/", "%", "=", "==", "!=", ">", "<", ">=", "<=", "&&", "||", "++", "--"};
const char *keywords[] = {
    "auto", "break", "case", "char", "const", "continue", "default","do", "double","else","enum", "extern","float","for", 
    "goto", "if", "inline", "int","long", "register","restrict","return","short","signed", "sizeof", "static","struct",
    "switch","typedef","union","unsigned","void", "volatile","while","_Alignas","_Alignof","_Atomic","_Bool","_Complex",
    "_Generic","_Imaginary", "_Noreturn", "_Static_assert", "_Thread_local"
};

int isInList(const char *word, const char *list[], int size) {
    for (int i = 0; i < size; i++) {
        if (strcmp(word, list[i]) == 0)
            return 1;
    }
    return 0;
}

int isConstant(const char *word) {
    int dotCount = 0, i = 0;
    if (word[0] == '-') i = 1; // allow negative
    for (; word[i] != '\0'; i++) {
        if (word[i] == '.') dotCount++;
        else if (!isdigit(word[i])) return 0;
    }
    return (dotCount <= 1 && i > (word[0] == '-'));
}

int isIdentifier(const char *word) {
    if (!isalpha(word[0]) && word[0] != '_') return 0;
    for (int i = 1; word[i] != '\0'; i++) {
        if (!isalnum(word[i]) && word[i] != '_')
            return 0;
    }
    return 1;
}

int main() {
    char input[200];
    printf("Enter input: ");
    fgets(input, sizeof(input), stdin);
    input[strcspn(input, "\n")] = '\0'; // remove newline

    int totalPunctuations = sizeof(punctuations) / sizeof(punctuations[0]);
    int totalParentheses = sizeof(parentheses) / sizeof(parentheses[0]);
    int totalOperands = sizeof(operands) / sizeof(operands[0]);
    int totalKeywords = sizeof(keywords) / sizeof(keywords[0]);

    char *token_keyword[50], *token_identifier[50], *token_operation[50];
    char *token_constant[50], *token_parenthesis[50], *token_punctuation[50], *token_invalid[50];
    int k=0, id=0, op=0, c=0, p=0, pu=0, inv=0;

    char temp[50];
    int j = 0;
    
    // Arrays to track parenthesis validity
    char *parenthesisTokens[50];
    int parenthesisValid[50] = {0}; // 0 = invalid, 1 = valid
    int parenIndex = 0;
    
    // Stack for parenthesis matching - store both the character and its position
    char parenthesisStack[50];
    int stackPosition[50];
    int stackTop = -1;

    for (int i = 0; input[i] != '\0'; i++) {
        char ch = input[i];
        if (isspace(ch))
            continue;

        // check single char tokens
        char single[3] = {ch, '\0'};
        char doubleOp[3] = {ch, input[i+1], '\0'};

        // check for 2-char operators
        if (isInList(doubleOp, operands, totalOperands)) {
            token_operation[op++] = strdup(doubleOp);
            i++;
        }
        else if (isInList(single, operands, totalOperands)) {
            // Check if this minus sign is part of a negative constant
            if (ch == '-' && (i == 0 || input[i-1] == '(' || isInList((char[]){input[i-1], '\0'}, operands, totalOperands))) {
                // Look ahead to see if this is followed by a digit (negative constant)
                if (isdigit(input[i+1]) || (input[i+1] == '.' && isdigit(input[i+2]))) {
                    j = 0;
                    temp[j++] = ch; // Include the minus sign
                    i++; // Move to the digit
                    while (isdigit(input[i]) || input[i] == '.' || input[i] == '-') {
                        temp[j++] = input[i++];
                    }
                    temp[j] = '\0';
                    i--; // Adjust position

                    if (isConstant(temp)) {
                        token_constant[c++] = strdup(temp);
                    } else {
                        token_invalid[inv++] = strdup(temp);
                    }
                } else {
                    token_operation[op++] = strdup(single);
                }
            } else {
                token_operation[op++] = strdup(single);
            }
        }
        else if (isInList(single, parentheses, totalParentheses)) {
            // Store the parenthesis token
            parenthesisTokens[parenIndex] = strdup(single);
            
            // Check for parenthesis matching
            if (ch == '(' || ch == '{' || ch == '[') {
                // Push opening parenthesis and its position
                stackTop++;
                parenthesisStack[stackTop] = ch;
                stackPosition[stackTop] = parenIndex;
                parenthesisValid[parenIndex] = 0; // Initially invalid until matched
            } else if (ch == ')' || ch == '}' || ch == ']') {
                // Check matching closing parenthesis
                if (stackTop == -1) {
                    // No matching opening parenthesis
                    parenthesisValid[parenIndex] = 0;
                } else {
                    char expected;
                    switch (ch) {
                        case ')': expected = '('; break;
                        case '}': expected = '{'; break;
                        case ']': expected = '['; break;
                    }
                    if (parenthesisStack[stackTop] == expected) {
                        // Valid match - mark both as valid
                        parenthesisValid[stackPosition[stackTop]] = 1;
                        parenthesisValid[parenIndex] = 1;
                        stackTop--;
                    } else {
                        // Mismatch
                        parenthesisValid[parenIndex] = 0;
                    }
                }
            }
            parenIndex++;
        }
        else if (isInList(single, punctuations, totalPunctuations)) {
            // Check if punctuation is followed by alphanumeric (invalid combination)
            if (isalnum(input[i+1]) || input[i+1] == '_') {
                // Invalid token: punctuation followed by identifier character
                j = 0;
                temp[j++] = ch;
                while (isalnum(input[i+1]) || input[i+1] == '_' || input[i+1] == '.') {
                    temp[j++] = input[++i];
                }
                temp[j] = '\0';
                token_invalid[inv++] = strdup(temp);
            } else {
                // Valid standalone punctuation
                token_punctuation[pu++] = strdup(single);
            }
        }
        else if (isalnum(ch) || ch == '_' || ch == '.') {
            j = 0;
            temp[j++] = ch;
            while (isalnum(input[i+1]) || input[i+1] == '_' || input[i+1] == '.') {
                temp[j++] = input[++i];
            }
            temp[j] = '\0';

            // classify word
            if (isInList(temp, keywords, totalKeywords))
                token_keyword[k++] = strdup(temp);
            else if (isConstant(temp))
                token_constant[c++] = strdup(temp);
            else if (isIdentifier(temp))
                token_identifier[id++] = strdup(temp);
            else
                token_invalid[inv++] = strdup(temp);
        }
        else {
            // Handle any other invalid characters
            char invalidChar[2] = {ch, '\0'};
            token_invalid[inv++] = strdup(invalidChar);
        }
    }

    // Any remaining opening parentheses in stack are unmatched
    while (stackTop >= 0) {
        parenthesisValid[stackPosition[stackTop]] = 0;
        stackTop--;
    }

    // Now categorize parentheses based on validity
    for (int i = 0; i < parenIndex; i++) {
        if (parenthesisValid[i]) {
            token_parenthesis[p++] = parenthesisTokens[i];
        } else {
            token_invalid[inv++] = parenthesisTokens[i];
        }
    }

    // output
    printf("token_keyword[%d]={", k);
    for (int i=0; i<k; i++) printf("%s%s", token_keyword[i], (i<k-1)?",":"");
    printf("}\n");

    printf("token_identifier[%d]={", id);
    for (int i=0; i<id; i++) printf("%s%s", token_identifier[i], (i<id-1)?",":"");
    printf("}\n");

    printf("token_operation[%d]={", op);
    for (int i=0; i<op; i++) printf("%s%s", token_operation[i], (i<op-1)?",":"");
    printf("}\n");

    printf("token_constant[%d]={", c);
    for (int i=0; i<c; i++) printf("%s%s", token_constant[i], (i<c-1)?",":"");
    printf("}\n");

    printf("token_parenthesis[%d]={", p);
    for (int i=0; i<p; i++) printf("%s%s", token_parenthesis[i], (i<p-1)?",":"");
    printf("}\n");

    printf("token_punctuation[%d]={", pu);
    for (int i=0; i<pu; i++) printf("%s%s", token_punctuation[i], (i<pu-1)?",":"");
    printf("}\n");

    printf("token_invalid[%d]={", inv);
    for (int i=0; i<inv; i++) printf("%s%s", token_invalid[i], (i<inv-1)?",":"");
    printf("}\n");

    return 0;
}
