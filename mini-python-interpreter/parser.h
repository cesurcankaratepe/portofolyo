#ifndef PARSER_H
#define PARSER_H

#include <vector>

#include "ast.h"
#include "token.h"

// Özyinelemeli inişli (recursive descent) çözümleyici.
// Token dizisini alır ve programın AST'sini kurar. İfade çözümleme
// fonksiyonları, operatör önceliğini düşükten yükseğe doğru kodlar:
// or -> and -> not -> karşılaştırma -> toplama -> çarpma -> tekli -> sonek.
class Parser {
public:
    explicit Parser(std::vector<Token> tokens);
    std::vector<StmtPtr> parse();

private:
    std::vector<Token> tokens;
    size_t pos = 0;

    // Yardımcı gezinme fonksiyonları.
    const Token& peek() const;
    const Token& peekNext() const;
    const Token& advance();
    bool check(TokenType type) const;
    bool accept(TokenType type);
    const Token& expect(TokenType type, const std::string& what);
    void skipNewlines();
    int currentLine() const;

    // Komut çözümleme.
    void parseStatementInto(std::vector<StmtPtr>& out);
    std::vector<StmtPtr> parseSuite();  // ':' sonrası gelen blok
    StmtPtr parseSimpleStatement();
    StmtPtr parseIfFrom(TokenType startKeyword);  // hem if hem elif için
    StmtPtr parseWhile();

    // İfade çözümleme (öncelik zinciri).
    ExprPtr parseExpr();
    ExprPtr parseOr();
    ExprPtr parseAnd();
    ExprPtr parseNot();
    ExprPtr parseComparison();
    ExprPtr parseAddSub();
    ExprPtr parseMulDiv();
    ExprPtr parseUnary();
    ExprPtr parsePostfix();  // çağrı, indeksleme, nokta erişimi
    ExprPtr parseAtom();
};

#endif
