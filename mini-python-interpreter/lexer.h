#ifndef LEXER_H
#define LEXER_H

#include <string>
#include <vector>

#include "token.h"

// Sözcüksel çözümleyici: kaynak metni token dizisine çevirir.
// En önemli görevi, Python tarzı girintiyi takip edip Indent/Dedent
// token'larını üretmektir.
class Lexer {
public:
    explicit Lexer(std::string source);
    std::vector<Token> tokenize();

private:
    std::string src;
    size_t pos = 0;        // kaynaktaki okuma konumu
    int line = 1;          // güncel satır numarası
    int bracketDepth = 0;  // parantez derinliği; içerideyken satır sonu yok sayılır
    std::vector<Token> tokens;
    std::vector<int> indentStack;  // girinti seviyeleri yığını

    void emit(TokenType type, const std::string& text = "");
    void emitNewline();
    bool handleLineStart();  // satır başındaki girintiyi ölçer
    void lexNumber();
    void lexNameOrKeyword();
    void lexOperator();
};

#endif
