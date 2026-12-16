#include <bits/stdc++.h>

using namespace std;

/*
acc = 93 - acc if acc < 100:

If
├─ cond: BinOp(<)
│   ├─ Var(acc)
│   └─ Num(100)
└─ body: Assign
    ├─ target: acc
    └─ value: BinOp(-)
        ├─ Num(93)
        └─ Var(acc)
*/

// --- variable table --- //
struct Table {
    unordered_map<string, long long> dict;
};
constexpr long long INIT = 2026;
constexpr string ACC = "acc";

// --- AST nodes --- //
enum class Tok { Acc, Num, Assign, Plus, Minus, Lt, Gt, If };

struct Expr {
    virtual long long eval(Table& table) = 0;
    virtual ~Expr() = default;
};

struct Stmt {
    virtual void exec(Table& table) = 0;
    virtual ~Stmt() = default;
};

struct NumNode final : Expr {
    NumNode(long long val) : val{val} {};
    long long eval(Table&) override {
        return val;
    };

    long long val;
};

struct VarNode final : Expr {
    VarNode(const string& name) : name{name} {};
    long long eval(Table& table) override {
        return table.dict[name];
    }

    string name;
};

using Op = Tok;
struct BinOpNode final : Expr {
    BinOpNode(Op op, unique_ptr<Expr> lhs, unique_ptr<Expr>(rhs))
        : op{op}, lhs{std::move(lhs)}, rhs{std::move(rhs)} {
    }
    long long eval(Table& table) override {
        switch (op) {
        case Op::Plus:
            return lhs->eval(table) + rhs->eval(table);
        case Op::Minus:
            return lhs->eval(table) - rhs->eval(table);
        case Op::Lt:
            return lhs->eval(table) < rhs->eval(table);
        case Op::Gt:
            return lhs->eval(table) > rhs->eval(table);
        default:
            return 0;
        }
    }

    Op op;
    unique_ptr<Expr> lhs;
    unique_ptr<Expr> rhs;
};

struct AssgnNode final : Stmt {
    void exec(Table& table) override {
        table.dict[target_name] = expr->eval(table);
    }

    string target_name;
    unique_ptr<Expr> expr;
};

struct IfNode final : Stmt {
    void exec(Table& table) override {
        if (cond_expr->eval(table)) {
            statement->exec(table);
        }
    }
    unique_ptr<Expr> cond_expr;
    unique_ptr<Stmt> statement;
};

struct ProgramNode {
    ProgramNode() {
        op_table.dict[ACC] = INIT;
    }

    long long getVar(const string& var) {
        return op_table.dict[var];
    }

    void exec() {
        for (auto& s : stmts) {
            s->exec(op_table);
        }
    }

    vector<unique_ptr<Stmt>> stmts;
    Table op_table;
};

// --- LEXER --- //
struct Token {
    Tok kind;
    long long val = 0;
};

const unordered_map<string, Tok> WORDS = {
    {"if", Tok::If},   {ACC, Tok::Acc}, {"=", Tok::Assign}, {"+", Tok::Plus},
    {"-", Tok::Minus}, {"<", Tok::Lt},  {">", Tok::Gt},
};

class Lexer {
  public:
    vector<vector<Token>> getTokens() noexcept {
        return tokens;
    }

    void lexicalParseLine(const string& line) {
        vector<Token> res;

        istringstream in(line);
        string word;
        while (in >> word) {
            res.push_back(toToken(word));
        }

        if (!res.empty()) {
            tokens.push_back(std::move(res));
        }
    }

  private:
    vector<vector<Token>> tokens;

    static Token toToken(const string& word) {
        if (auto it = WORDS.find(word); it != WORDS.end()) {
            return {.kind = it->second};
        }

        long long val = 0;
        auto [ptr, ec] =
            std::from_chars(word.data(), word.data() + word.size(), val);
        if (ec == std::errc{} && ptr == word.data() + word.size()) {
            return {.kind = Tok::Num, .val = val};
        }

        throw runtime_error("lexer: unknown word '" + word + "'");
    }
};

// --- PARSER --- //
class Parser {
    /*
    grammar:
        program    := stmt*
        stmt       := assign ('if' comparison)?
        assign     := 'acc' '=' expr
        comparison := expr (('<' | '>') expr)?
        expr       := term (('+' | '-') term)*
        term       := NUM | 'acc'
    */
  public:
    Parser(vector<vector<Token>>&& tokens) : tokens{std::move(tokens)} {};
    long long eval() {
        auto prog = parseProgram();
        prog.exec();
        return prog.getVar(ACC);
    }

  private:
    vector<vector<Token>> tokens;
    int i{0};   // current line
    int pos{0}; // current token within that line

    // program := stmt*
    ProgramNode parseProgram() {
        ProgramNode program;
        for (i = 0; i < (int)tokens.size(); ++i) {
            pos = 0;
            program.stmts.push_back(parseStmt());
            if (peek().has_value()) {
                fail("unexpected token after the statement");
            }
        }
        return program;
    }

    // stmt := assign ('if' comparison)?
    unique_ptr<Stmt> parseStmt() {
        unique_ptr<Stmt> stmt = parseAssign();

        if (auto p = peek(); p.has_value() && p->kind == Tok::If) {
            advance(); // consume 'if'
            auto node = make_unique<IfNode>();
            node->cond_expr = parseComparison();
            node->statement = std::move(stmt);
            stmt = std::move(node);
        }

        return stmt;
    }

    // assign := 'acc' '=' expr
    unique_ptr<AssgnNode> parseAssign() {
        expectTok(Tok::Acc);
        expectTok(Tok::Assign);

        auto node = make_unique<AssgnNode>();
        node->target_name = ACC;
        node->expr = parseExpr();
        return node;
    }

    // comparison := expr (('<' | '>') expr)?
    unique_ptr<Expr> parseComparison() {
        auto left = parseExpr();
        if (auto op = peek();
            op.has_value() && (op->kind == Tok::Gt || op->kind == Tok::Lt)) {
            advance(); // consume op
            auto right = parseExpr();
            left = make_unique<BinOpNode>(op->kind, std::move(left),
                                          std::move(right));
        }
        return left;
    }

    //  expr := term (('+' | '-') term)*
    unique_ptr<Expr> parseExpr() {
        auto left = parseTerm();

        while (true) {
            auto op = peek();
            if (!op.has_value() ||
                (op->kind != Tok::Plus && op->kind != Tok::Minus)) {
                break;
            }
            advance(); // consume op
            auto right = parseTerm();
            left = make_unique<BinOpNode>(op->kind, std::move(left),
                                          std::move(right));
        }

        return left;
    }

    // term := NUM | 'acc'
    unique_ptr<Expr> parseTerm() {
        auto tok = peek();
        if (!tok.has_value()) {
            fail("expected a number or acc, but the line ended");
        }

        if (tok->kind == Tok::Acc) {
            advance();
            return make_unique<VarNode>(ACC);
        }
        if (tok->kind == Tok::Num) {
            advance();
            return make_unique<NumNode>(tok->val);
        }

        fail("expected a number or acc");
    }

    // --- helpers --- //
    optional<Token> peek() const {
        if (pos >= (int)tokens[i].size()) {
            return nullopt;
        }
        return tokens[i][pos];
    }

    void advance() {
        ++pos;
    }

    Token expectTok(Tok kind) {
        auto tok = peek();
        if (!tok.has_value() || tok->kind != kind) {
            fail("unexpected token");
        }
        advance();
        return *tok;
    }

    [[noreturn]] void fail(const string& msg) const {
        throw runtime_error("parser: line " + to_string(i + 1) + ", token " +
                            to_string(pos + 1) + ": " + msg);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string line;

    Lexer l;
    while (getline(cin, line)) {
        l.lexicalParseLine(line);
    }

    Parser p{l.getTokens()};
    auto res = p.eval();
    cout << "res=" << res << endl;

    return 0;
}