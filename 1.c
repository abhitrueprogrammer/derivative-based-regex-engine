#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

typedef enum {
    EMPTY,      // ∅ matches nothing
    EPSILON,    // ε matches empty string
    CHAR,       // single character
    ALT,        // alternation: r1 | r2
    SEQ,        // concatenation: r1 r2
    STAR        // Kleene star: r*
} RegexType;

typedef struct Regex {
    RegexType type;
    char c; // used if type == CHAR
    struct Regex *left;  // used if ALT or SEQ
    struct Regex *right; // used if ALT or SEQ
    struct Regex *expr;  // used if STAR
} Regex;

// Helper constructors
Regex* make_empty() {
    Regex* r = malloc(sizeof(Regex));
    r->type = EMPTY;
    return r;
}

Regex* make_epsilon() {
    Regex* r = malloc(sizeof(Regex));
    r->type = EPSILON;
    return r;
}

Regex* make_char(char c) {
    Regex* r = malloc(sizeof(Regex));
    r->type = CHAR;
    r->c = c;
    return r;
}

Regex* make_alt(Regex* l, Regex* r) {
    Regex* re = malloc(sizeof(Regex));
    re->type = ALT;
    re->left = l;
    re->right = r;
    return re;
}

Regex* make_seq(Regex* l, Regex* r) {
    Regex* re = malloc(sizeof(Regex));
    re->type = SEQ;
    re->left = l;
    re->right = r;
    return re;
}

Regex* make_star(Regex* e) {
    Regex* re = malloc(sizeof(Regex));
    re->type = STAR;
    re->expr = e;
    return re;
}

// Deep copy regex
Regex* regex_copy(Regex* r) {
    if (!r) return NULL;
    Regex* c = malloc(sizeof(Regex));
    c->type = r->type;
    c->c = r->c;
    switch(r->type) {
        case EMPTY: case EPSILON: case CHAR:
            break;
        case ALT: case SEQ:
            c->left = regex_copy(r->left);
            c->right = regex_copy(r->right);
            break;
        case STAR:
            c->expr = regex_copy(r->expr);
            break;
    }
    return c;
}

// Free regex memory
void regex_free(Regex* r) {
    if (!r) return;
    switch(r->type) {
        case ALT: case SEQ:
            regex_free(r->left);
            regex_free(r->right);
            break;
        case STAR:
            regex_free(r->expr);
            break;
        default:
            break;
    }
    free(r);
}

// Nullable: checks if regex matches empty string
bool nullable(Regex* r) {
    switch(r->type) {
        case EMPTY: return false;
        case EPSILON: return true;
        case CHAR: return false;
        case ALT:
            return nullable(r->left) || nullable(r->right);
        case SEQ:
            return nullable(r->left) && nullable(r->right);
        case STAR:
            return true;
    }
    return false; // just to silence warnings
}

// Simplify function for some cases
Regex* simplify(Regex* r) {
    if (!r) return NULL;
    switch(r->type) {
        case ALT:
            if (r->left->type == EMPTY) {
                Regex* right = r->right;
                free(r->left);
                free(r);
                return right;
            }
            if (r->right->type == EMPTY) {
                Regex* left = r->left;
                free(r->right);
                free(r);
                return left;
            }
            break;
        case SEQ:
            if (r->left->type == EMPTY || r->right->type == EMPTY) {
                regex_free(r->left);
                regex_free(r->right);
                free(r);
                return make_empty();
            }
            if (r->left->type == EPSILON) {
                Regex* right = r->right;
                free(r->left);
                free(r);
                return right;
            }
            if (r->right->type == EPSILON) {
                Regex* left = r->left;
                free(r->right);
                free(r);
                return left;
            }
            break;
        default:
            break;
    }
    return r;
}

// Derivative of regex w.r.t. character c
Regex* derivative(Regex* r, char c) {
    switch(r->type) {
        case EMPTY:
            return make_empty();
        case EPSILON:
            return make_empty();
        case CHAR:
            return (r->c == c) ? make_epsilon() : make_empty();
        case ALT: {
            Regex* dl = derivative(r->left, c);
            Regex* dr = derivative(r->right, c);
            Regex* res = make_alt(dl, dr);
            return simplify(res);
        }
        case SEQ: {
            Regex* dl = derivative(r->left, c);
            if (nullable(r->left)) {
                Regex* res1 = make_seq(dl, regex_copy(r->right));
                Regex* dr = derivative(r->right, c);
                Regex* res = make_alt(res1, dr);
                return simplify(res);
            } else {
                Regex* res = make_seq(dl, regex_copy(r->right));
                return simplify(res);
            }
        }
        case STAR: {
            Regex* d = derivative(r->expr, c);
            Regex* res = make_seq(d, regex_copy(r));
            return simplify(res);
        }
    }
    return make_empty(); // default fallback
}

// Match function: checks if input string matches regex r
bool matches(Regex* r, const char* input) {
    Regex* current = regex_copy(r);
    for (size_t i = 0; i < strlen(input); i++) {
        Regex* d = derivative(current, input[i]);
        regex_free(current);
        current = d;
    }
    bool res = nullable(current);
    regex_free(current);
    return res;
}

// Helper function to print regex (for debugging)
void print_regex(Regex* r) {
    if (!r) return;
    switch(r->type) {
        case EMPTY:
            printf("∅");
            break;
        case EPSILON:
            printf("ε");
            break;
        case CHAR:
            printf("%c", r->c);
            break;
        case ALT:
            printf("(");
            print_regex(r->left);
            printf("|");
            print_regex(r->right);
            printf(")");
            break;
        case SEQ:
            printf("(");
            print_regex(r->left);
            printf(".");
            print_regex(r->right);
            printf(")");
            break;
        case STAR:
            print_regex(r->expr);
            printf("*");
            break;
    }
}

int main() {
    // Example regex: a b*  (a followed by zero or more b)
    Regex* r = make_seq(make_char('a'), make_star(make_char('b')));
    const char* tests[] = {"a", "ab", "abb", "b", "ba", ""};

    for(int i = 0; i < 6; i++) {
        printf("Match \"%s\" against regex ", tests[i]);
        print_regex(r);
        printf(": %s\n", matches(r, tests[i]) ? "YES" : "NO");
    }

    regex_free(r);
    return 0;
}
