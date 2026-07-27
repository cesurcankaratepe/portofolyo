#ifndef AST_H
#define AST_H

#include <memory>
#include <string>
#include <vector>

// Soyut Sözdizim Ağacı (AST). Parser, token dizisinden bu ağacı kurar;
// interpreter ise ağacı dolaşarak programı çalıştırır.
// İfadeler (Expr) bir değer üretir, komutlar (Stmt) bir eylem yapar.

// Tüm ifade düğümlerinin ortak tabanı. kind alanı, hangi alt türde olduğumuzu
// söyler; interpreter buna bakıp doğru alt sınıfa static_cast yapar.
struct Expr {
    enum class Kind { IntLit, BoolLit, Name, Unary, Binary, Compare, BoolOp, Call, Index, Attr };
    Kind kind;
    int line;
    virtual ~Expr() = default;

protected:
    Expr(Kind k, int l) : kind(k), line(l) {}
};

using ExprPtr = std::shared_ptr<Expr>;

// Tam sayı sabiti, örn. 42
struct IntLit : Expr {
    long long value;
    IntLit(long long v, int l) : Expr(Kind::IntLit, l), value(v) {}
};

// Mantıksal sabit: True veya False
struct BoolLit : Expr {
    bool value;
    BoolLit(bool v, int l) : Expr(Kind::BoolLit, l), value(v) {}
};

// Değişken adı, örn. x
struct NameExpr : Expr {
    std::string name;
    NameExpr(std::string n, int l) : Expr(Kind::Name, l), name(std::move(n)) {}
};

// Tek operandlı işlem: -x, +x veya not x
struct UnaryExpr : Expr {
    std::string op;
    ExprPtr operand;
    UnaryExpr(std::string o, ExprPtr e, int l)
        : Expr(Kind::Unary, l), op(std::move(o)), operand(std::move(e)) {}
};

// Aritmetik işlem: + - * / // %
struct BinaryExpr : Expr {
    std::string op;
    ExprPtr left;
    ExprPtr right;
    BinaryExpr(std::string o, ExprPtr a, ExprPtr b, int l)
        : Expr(Kind::Binary, l), op(std::move(o)), left(std::move(a)), right(std::move(b)) {}
};

// Karşılaştırma: == != < > <= >=
struct CompareExpr : Expr {
    std::string op;
    ExprPtr left;
    ExprPtr right;
    CompareExpr(std::string o, ExprPtr a, ExprPtr b, int l)
        : Expr(Kind::Compare, l), op(std::move(o)), left(std::move(a)), right(std::move(b)) {}
};

// Kısa devreli mantıksal işlem: and / or
struct BoolOpExpr : Expr {
    std::string op;
    ExprPtr left;
    ExprPtr right;
    BoolOpExpr(std::string o, ExprPtr a, ExprPtr b, int l)
        : Expr(Kind::BoolOp, l), op(std::move(o)), left(std::move(a)), right(std::move(b)) {}
};

// Fonksiyon/metot çağrısı: print(...), list(), nums.append(3)
struct CallExpr : Expr {
    ExprPtr callee;
    std::vector<ExprPtr> args;
    CallExpr(ExprPtr c, int l) : Expr(Kind::Call, l), callee(std::move(c)) {}
};

// Liste elemanına erişim: nums[i]
struct IndexExpr : Expr {
    ExprPtr object;
    ExprPtr index;
    IndexExpr(ExprPtr o, ExprPtr i, int l)
        : Expr(Kind::Index, l), object(std::move(o)), index(std::move(i)) {}
};

// Nokta ile üye erişimi: nums.append  (yalnızca çağrı içinde anlamlı)
struct AttrExpr : Expr {
    ExprPtr object;
    std::string name;
    AttrExpr(ExprPtr o, std::string n, int l)
        : Expr(Kind::Attr, l), object(std::move(o)), name(std::move(n)) {}
};

// Tüm komut düğümlerinin ortak tabanı.
struct Stmt {
    enum class Kind { Assign, ExprStmt, If, While, Break, Continue, Pass };
    Kind kind;
    int line;
    virtual ~Stmt() = default;

protected:
    Stmt(Kind k, int l) : kind(k), line(l) {}
};

using StmtPtr = std::shared_ptr<Stmt>;

// Atama: x = 5  ya da  nums[i] = 5
struct AssignStmt : Stmt {
    ExprPtr target;
    ExprPtr value;
    AssignStmt(ExprPtr t, ExprPtr v, int l)
        : Stmt(Kind::Assign, l), target(std::move(t)), value(std::move(v)) {}
};

// Değeri kullanılmayan ifade (örn. nums.append(3) tek başına bir satırsa)
struct ExprStmt : Stmt {
    ExprPtr expr;
    ExprStmt(ExprPtr e, int l) : Stmt(Kind::ExprStmt, l), expr(std::move(e)) {}
};

// if / elif / else. elif zinciri, elseBody içine yeni bir IfStmt olarak konur.
struct IfStmt : Stmt {
    ExprPtr condition;
    std::vector<StmtPtr> thenBody;
    std::vector<StmtPtr> elseBody;
    IfStmt(ExprPtr c, int l) : Stmt(Kind::If, l), condition(std::move(c)) {}
};

// while döngüsü
struct WhileStmt : Stmt {
    ExprPtr condition;
    std::vector<StmtPtr> body;
    WhileStmt(ExprPtr c, int l) : Stmt(Kind::While, l), condition(std::move(c)) {}
};

struct BreakStmt : Stmt {
    explicit BreakStmt(int l) : Stmt(Kind::Break, l) {}
};

struct ContinueStmt : Stmt {
    explicit ContinueStmt(int l) : Stmt(Kind::Continue, l) {}
};

struct PassStmt : Stmt {
    explicit PassStmt(int l) : Stmt(Kind::Pass, l) {}
};

#endif
