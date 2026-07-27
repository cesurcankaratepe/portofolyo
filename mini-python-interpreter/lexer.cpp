#include "lexer.h"

#include <cctype>
#include <cstdlib>
#include <unordered_map>

#include "error.h"

Lexer::Lexer(std::string source) : src(std::move(source)) {}

// Anahtar kelimeler. Bir isim okuduğumuzda önce bu tabloya bakarız;
// tabloda varsa ilgili keyword token'ı, yoksa normal Name token'ı üretiriz.
static const std::unordered_map<std::string, TokenType>& keywordTable() {
    static const std::unordered_map<std::string, TokenType> table = {
        {"True", TokenType::KwTrue},
        {"False", TokenType::KwFalse},
        {"if", TokenType::KwIf},
        {"elif", TokenType::KwElif},
        {"else", TokenType::KwElse},
        {"while", TokenType::KwWhile},
        {"break", TokenType::KwBreak},
        {"continue", TokenType::KwContinue},
        {"pass", TokenType::KwPass},
        {"and", TokenType::KwAnd},
        {"or", TokenType::KwOr},
        {"not", TokenType::KwNot}};
    return table;
}

void Lexer::emit(TokenType type, const std::string& text) {
    Token token;
    token.type = type;
    token.text = text;
    token.intValue = 0;
    token.line = line;
    tokens.push_back(token);
}

// Satır sonu token'ı ekler. Üst üste iki Newline çıkmasını engelliyoruz,
// böylece boş satırlar fazladan token üretmez.
void Lexer::emitNewline() {
    if (tokens.empty()) {
        return;
    }
    if (tokens.back().type == TokenType::Newline) {
        return;
    }
    emit(TokenType::Newline);
}

// Bir satırın başındaki girintiyi ölçer. Boş satırları ve yorum satırlarını
// atlar. Girinti arttıysa Indent, azaldıysa gerektiği kadar Dedent üretir.
// İçerikli bir satır bulduysa true, atlanması gereken bir satırsa false döner.
bool Lexer::handleLineStart() {
    size_t scan = pos;
    int width = 0;
    // Baştaki boşluk ve sekmeleri say (her ikisi de bir birim sayılır).
    while (scan < src.size() && (src[scan] == ' ' || src[scan] == '\t')) {
        width++;
        scan++;
    }

    if (scan >= src.size()) {
        pos = scan;
        return false;
    }

    char c = src[scan];
    if (c == '\r') {
        pos = scan + 1;
        return false;
    }
    if (c == '\n') {
        // Tamamen boş satır: girintiyi etkilemez, atla.
        line++;
        pos = scan + 1;
        return false;
    }
    if (c == '#') {
        // Sadece yorumdan oluşan satır: sonuna kadar atla.
        while (scan < src.size() && src[scan] != '\n') {
            scan++;
        }
        if (scan < src.size()) {
            line++;
            scan++;
        }
        pos = scan;
        return false;
    }

    // Yığın mekanizması: tepedeki değerle karşılaştır.
    if (width > indentStack.back()) {
        // Daha derin girinti -> yeni blok başladı.
        indentStack.push_back(width);
        emit(TokenType::Indent);
    } else if (width < indentStack.back()) {
        // Daha sığ girinti -> bir veya birden fazla blok kapandı.
        while (width < indentStack.back()) {
            indentStack.pop_back();
            emit(TokenType::Dedent);
        }
        // Yeni girinti seviyesi bilinen bir seviyeyle eşleşmiyorsa hata.
        if (width != indentStack.back()) {
            throw InterpreterError("inconsistent indentation at line " + std::to_string(line));
        }
    }

    pos = scan;
    return true;
}

// Tam sayı okur (dilde kayan noktalı sayı yok).
void Lexer::lexNumber() {
    size_t start = pos;
    while (pos < src.size() && std::isdigit(static_cast<unsigned char>(src[pos]))) {
        pos++;
    }
    std::string text = src.substr(start, pos - start);
    Token token;
    token.type = TokenType::Number;
    token.text = text;
    token.intValue = std::strtoll(text.c_str(), nullptr, 10);
    token.line = line;
    tokens.push_back(token);
}

// Bir kelime okur ve anahtar kelime mi yoksa normal isim mi olduğuna karar verir.
void Lexer::lexNameOrKeyword() {
    size_t start = pos;
    while (pos < src.size() &&
           (std::isalnum(static_cast<unsigned char>(src[pos])) || src[pos] == '_')) {
        pos++;
    }
    std::string word = src.substr(start, pos - start);
    auto it = keywordTable().find(word);
    if (it != keywordTable().end()) {
        emit(it->second, word);
    } else {
        emit(TokenType::Name, word);
    }
}

// Operatör ve noktalama işaretlerini okur. Önce iki karakterli operatörlere
// (//, ==, !=, <=, >=) bakıp sonra tek karakterlilere geçiyoruz.
void Lexer::lexOperator() {
    char c = src[pos];
    char next = (pos + 1 < src.size()) ? src[pos + 1] : '\0';

    if (c == '/' && next == '/') {
        emit(TokenType::DoubleSlash, "//");
        pos += 2;
        return;
    }
    if (c == '=' && next == '=') {
        emit(TokenType::EqEq, "==");
        pos += 2;
        return;
    }
    if (c == '!' && next == '=') {
        emit(TokenType::NotEq, "!=");
        pos += 2;
        return;
    }
    if (c == '<' && next == '=') {
        emit(TokenType::LessEq, "<=");
        pos += 2;
        return;
    }
    if (c == '>' && next == '=') {
        emit(TokenType::GreaterEq, ">=");
        pos += 2;
        return;
    }

    switch (c) {
        case '+': emit(TokenType::Plus, "+"); pos++; return;
        case '-': emit(TokenType::Minus, "-"); pos++; return;
        case '*': emit(TokenType::Star, "*"); pos++; return;
        case '/': emit(TokenType::Slash, "/"); pos++; return;
        case '%': emit(TokenType::Percent, "%"); pos++; return;
        case '=': emit(TokenType::Assign, "="); pos++; return;
        case '<': emit(TokenType::Less, "<"); pos++; return;
        case '>': emit(TokenType::Greater, ">"); pos++; return;
        case '(': emit(TokenType::LParen, "("); bracketDepth++; pos++; return;
        case ')': emit(TokenType::RParen, ")"); if (bracketDepth > 0) bracketDepth--; pos++; return;
        case '[': emit(TokenType::LBracket, "["); bracketDepth++; pos++; return;
        case ']': emit(TokenType::RBracket, "]"); if (bracketDepth > 0) bracketDepth--; pos++; return;
        case ':': emit(TokenType::Colon, ":"); pos++; return;
        case ',': emit(TokenType::Comma, ","); pos++; return;
        case '.': emit(TokenType::Dot, "."); pos++; return;
    }

    throw InterpreterError(std::string("unexpected character '") + c + "' at line " +
                           std::to_string(line));
}

// Ana döngü: tüm kaynağı tarayıp token listesini oluşturur.
std::vector<Token> Lexer::tokenize() {
    indentStack.push_back(0);  // taban seviye sıfır girinti
    bool atLineStart = true;

    while (pos < src.size()) {
        // Yeni bir mantıksal satırın başındaysak önce girintiyi işle.
        if (atLineStart && bracketDepth == 0) {
            if (!handleLineStart()) {
                continue;  // boş/yorum satırı atlandı
            }
            atLineStart = false;
        }

        char c = src[pos];

        if (c == ' ' || c == '\t' || c == '\r') {
            pos++;
            continue;
        }
        if (c == '#') {
            // Satır içi yorum: satır sonuna kadar atla.
            while (pos < src.size() && src[pos] != '\n') {
                pos++;
            }
            continue;
        }
        if (c == '\n') {
            line++;
            pos++;
            if (bracketDepth == 0) {
                emitNewline();
                atLineStart = true;
            }
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            lexNumber();
            continue;
        }
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            lexNameOrKeyword();
            continue;
        }

        lexOperator();
    }

    // Dosya sonu: son satırı kapat, açık kalan tüm blokları Dedent ile kapat.
    if (!tokens.empty() && tokens.back().type != TokenType::Newline) {
        emitNewline();
    }
    while (indentStack.back() > 0) {
        indentStack.pop_back();
        emit(TokenType::Dedent);
    }
    emit(TokenType::EndOfFile);
    return tokens;
}
