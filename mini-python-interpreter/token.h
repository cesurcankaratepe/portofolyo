#ifndef TOKEN_H
#define TOKEN_H

#include <string>

// Lexer'in kaynak metni böldüğü en küçük anlamlı birim: token.
// Bu enum, üretebileceğimiz tüm token çeşitlerini listeler.
enum class TokenType {
    Newline,      // satır sonu (mantıksal komut bitişi)
    Indent,       // bir bloğa girildiğinde girinti artışı
    Dedent,       // bloktan çıkıldığında girinti azalışı
    EndOfFile,    // dosyanın sonu
    Name,         // değişken / fonksiyon adı (örn. x, nums, print)
    Number,       // tam sayı sabiti
    KwTrue,
    KwFalse,
    KwIf,
    KwElif,
    KwElse,
    KwWhile,
    KwBreak,
    KwContinue,
    KwPass,
    KwAnd,
    KwOr,
    KwNot,
    Plus,         // +
    Minus,        // -
    Star,         // *
    Slash,        // /
    DoubleSlash,  // //
    Percent,      // %
    Assign,       // =
    EqEq,         // ==
    NotEq,        // !=
    Less,         // <
    Greater,      // >
    LessEq,       // <=
    GreaterEq,    // >=
    LParen,       // (
    RParen,       // )
    LBracket,     // [
    RBracket,     // ]
    Colon,        // :
    Comma,        // ,
    Dot           // .
};

// Tek bir token: türü, kaynaktaki ham metni, sayı değeri ve hangi satırda
// bulunduğu. Satır numarasını hata mesajlarında kullanıyoruz.
struct Token {
    TokenType type;
    std::string text;
    long long intValue;  // yalnızca Number türü için anlamlı
    int line;
};

#endif
