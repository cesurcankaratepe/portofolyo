#include "parser.h"

#include "error.h"

Parser::Parser(std::vector<Token> toks) : tokens(std::move(toks)) {}

const Token& Parser::peek() const {
    return tokens[pos];
}

const Token& Parser::peekNext() const {
    if (pos + 1 < tokens.size()) {
        return tokens[pos + 1];
    }
    return tokens.back();
}

const Token& Parser::advance() {
    return tokens[pos++];
}

bool Parser::check(TokenType type) const {
    return tokens[pos].type == type;
}

bool Parser::accept(TokenType type) {
    if (check(type)) {
        pos++;
        return true;
    }
    return false;
}

// Beklenen token gelmezse sözdizimi hatası fırlatır.
const Token& Parser::expect(TokenType type, const std::string& what) {
    if (!check(type)) {
        throw InterpreterError("expected " + what + " at line " + std::to_string(currentLine()));
    }
    return advance();
}

void Parser::skipNewlines() {
    while (check(TokenType::Newline)) {
        pos++;
    }
}

int Parser::currentLine() const {
    return tokens[pos].line;
}

// Programın tamamını çözümler: dosya sonuna kadar komutları toplar.
std::vector<StmtPtr> Parser::parse() {
    std::vector<StmtPtr> program;
    skipNewlines();
    while (!check(TokenType::EndOfFile)) {
        parseStatementInto(program);
        skipNewlines();
    }
    return program;
}

// Tek bir komutu çözümleyip listeye ekler. if/while bileşik komutlardır;
// diğerleri basit komuttur ve sonunda bir satır sonu beklenir.
void Parser::parseStatementInto(std::vector<StmtPtr>& out) {
    if (check(TokenType::KwIf)) {
        out.push_back(parseIfFrom(TokenType::KwIf));
        return;
    }
    if (check(TokenType::KwWhile)) {
        out.push_back(parseWhile());
        return;
    }

    out.push_back(parseSimpleStatement());
    if (check(TokenType::Newline)) {
        advance();
    } else if (!check(TokenType::EndOfFile) && !check(TokenType::Dedent)) {
        throw InterpreterError("expected newline at line " + std::to_string(currentLine()));
    }
}

// ':' sonrası gelen blok. İki biçim var: ya satır sonu + girintili blok,
// ya da aynı satırda tek bir basit komut (örn. "if x: print(1)").
std::vector<StmtPtr> Parser::parseSuite() {
    expect(TokenType::Colon, "':'");
    std::vector<StmtPtr> body;

    if (check(TokenType::Newline)) {
        advance();
        expect(TokenType::Indent, "an indented block");
        // Indent ile Dedent arasındaki tüm komutlar bu bloğa aittir.
        while (!check(TokenType::Dedent) && !check(TokenType::EndOfFile)) {
            parseStatementInto(body);
        }
        expect(TokenType::Dedent, "dedent");
    } else {
        body.push_back(parseSimpleStatement());
        if (check(TokenType::Newline)) {
            advance();
        }
    }

    return body;
}

// Tek satırlık (basit) komutlar: break, continue, pass, atama ve ifade.
StmtPtr Parser::parseSimpleStatement() {
    int line = currentLine();

    if (check(TokenType::KwBreak)) {
        advance();
        return std::make_shared<BreakStmt>(line);
    }
    if (check(TokenType::KwContinue)) {
        advance();
        return std::make_shared<ContinueStmt>(line);
    }
    if (check(TokenType::KwPass)) {
        advance();
        return std::make_shared<PassStmt>(line);
    }

    // Önce bir ifade çözümle. Ardından '=' gelirse bu bir atamadır.
    ExprPtr expr = parseExpr();

    if (check(TokenType::Assign)) {
        int assignLine = currentLine();
        advance();
        ExprPtr value = parseExpr();
        // Sadece değişken adına veya liste elemanına atama yapılabilir.
        if (expr->kind != Expr::Kind::Name && expr->kind != Expr::Kind::Index) {
            throw InterpreterError("cannot assign to expression at line " +
                                   std::to_string(assignLine));
        }
        return std::make_shared<AssignStmt>(expr, value, assignLine);
    }

    return std::make_shared<ExprStmt>(expr, line);
}

// if ve elif aynı yapıya sahip olduğu için tek fonksiyonla çözülür.
// elif zinciri, dıştaki if'in elseBody'sine iç içe IfStmt olarak yerleşir.
StmtPtr Parser::parseIfFrom(TokenType startKeyword) {
    int line = currentLine();
    expect(startKeyword, "'if'");
    ExprPtr condition = parseExpr();
    auto node = std::make_shared<IfStmt>(condition, line);
    node->thenBody = parseSuite();

    if (check(TokenType::KwElif)) {
        node->elseBody.push_back(parseIfFrom(TokenType::KwElif));
    } else if (check(TokenType::KwElse)) {
        advance();
        node->elseBody = parseSuite();
    }

    return node;
}

StmtPtr Parser::parseWhile() {
    int line = currentLine();
    expect(TokenType::KwWhile, "'while'");
    ExprPtr condition = parseExpr();
    auto node = std::make_shared<WhileStmt>(condition, line);
    node->body = parseSuite();
    return node;
}

ExprPtr Parser::parseExpr() {
    return parseOr();
}

// En düşük öncelik: or
ExprPtr Parser::parseOr() {
    ExprPtr left = parseAnd();
    while (check(TokenType::KwOr)) {
        int line = currentLine();
        advance();
        ExprPtr right = parseAnd();
        left = std::make_shared<BoolOpExpr>("or", left, right, line);
    }
    return left;
}

// or'dan bir tık yüksek öncelik: and
ExprPtr Parser::parseAnd() {
    ExprPtr left = parseNot();
    while (check(TokenType::KwAnd)) {
        int line = currentLine();
        advance();
        ExprPtr right = parseNot();
        left = std::make_shared<BoolOpExpr>("and", left, right, line);
    }
    return left;
}

// not, karşılaştırmadan daha düşük öncelikli olduğu için burada ele alınır:
// "not a == b" ifadesi "not (a == b)" gibi çözülür.
ExprPtr Parser::parseNot() {
    if (check(TokenType::KwNot)) {
        int line = currentLine();
        advance();
        ExprPtr operand = parseNot();
        return std::make_shared<UnaryExpr>("not", operand, line);
    }
    return parseComparison();
}

static bool isCompareToken(TokenType type) {
    return type == TokenType::EqEq || type == TokenType::NotEq || type == TokenType::Less ||
           type == TokenType::Greater || type == TokenType::LessEq || type == TokenType::GreaterEq;
}

static std::string compareText(TokenType type) {
    switch (type) {
        case TokenType::EqEq: return "==";
        case TokenType::NotEq: return "!=";
        case TokenType::Less: return "<";
        case TokenType::Greater: return ">";
        case TokenType::LessEq: return "<=";
        case TokenType::GreaterEq: return ">=";
        default: return "";
    }
}

// Karşılaştırma. Python gibi zincirlemeyi destekler: "0 < x < 10" ifadesi
// "(0 < x) and (x < 10)" olarak kurulur.
ExprPtr Parser::parseComparison() {
    ExprPtr left = parseAddSub();
    if (!isCompareToken(peek().type)) {
        return left;
    }

    ExprPtr result;
    ExprPtr previous = left;
    while (isCompareToken(peek().type)) {
        int line = currentLine();
        std::string op = compareText(peek().type);
        advance();
        ExprPtr right = parseAddSub();
        ExprPtr comparison = std::make_shared<CompareExpr>(op, previous, right, line);
        if (result) {
            result = std::make_shared<BoolOpExpr>("and", result, comparison, line);
        } else {
            result = comparison;
        }
        previous = right;  // zincirde bir sonraki karşılaştırmanın sol tarafı
    }
    return result;
}

// Toplama ve çıkarma (soldan birleşmeli).
ExprPtr Parser::parseAddSub() {
    ExprPtr left = parseMulDiv();
    while (check(TokenType::Plus) || check(TokenType::Minus)) {
        int line = currentLine();
        std::string op = check(TokenType::Plus) ? "+" : "-";
        advance();
        ExprPtr right = parseMulDiv();
        left = std::make_shared<BinaryExpr>(op, left, right, line);
    }
    return left;
}

// Çarpma, bölme, taban bölme ve mod (soldan birleşmeli).
ExprPtr Parser::parseMulDiv() {
    ExprPtr left = parseUnary();
    while (check(TokenType::Star) || check(TokenType::Slash) ||
           check(TokenType::DoubleSlash) || check(TokenType::Percent)) {
        int line = currentLine();
        std::string op;
        switch (peek().type) {
            case TokenType::Star: op = "*"; break;
            case TokenType::Slash: op = "/"; break;
            case TokenType::DoubleSlash: op = "//"; break;
            default: op = "%"; break;
        }
        advance();
        ExprPtr right = parseUnary();
        left = std::make_shared<BinaryExpr>(op, left, right, line);
    }
    return left;
}

// Tekli işaret: -x, +x
ExprPtr Parser::parseUnary() {
    if (check(TokenType::Minus) || check(TokenType::Plus)) {
        int line = currentLine();
        std::string op = check(TokenType::Minus) ? "-" : "+";
        advance();
        ExprPtr operand = parseUnary();
        return std::make_shared<UnaryExpr>(op, operand, line);
    }
    return parsePostfix();
}

// Atomdan sonra gelebilecek sonek işlemleri: çağrı '(...)', indeks '[...]'
// ve nokta erişimi '.ad'. Bunlar zincirlenebilir (örn. nums.append).
ExprPtr Parser::parsePostfix() {
    ExprPtr node = parseAtom();
    while (true) {
        if (check(TokenType::LParen)) {
            int line = currentLine();
            advance();
            auto call = std::make_shared<CallExpr>(node, line);
            while (!check(TokenType::RParen)) {
                call->args.push_back(parseExpr());
                if (!check(TokenType::RParen)) {
                    expect(TokenType::Comma, "','");
                }
            }
            expect(TokenType::RParen, "')'");
            node = call;
        } else if (check(TokenType::LBracket)) {
            int line = currentLine();
            advance();
            ExprPtr index = parseExpr();
            expect(TokenType::RBracket, "']'");
            node = std::make_shared<IndexExpr>(node, index, line);
        } else if (check(TokenType::Dot)) {
            int line = currentLine();
            advance();
            std::string name = expect(TokenType::Name, "attribute name").text;
            node = std::make_shared<AttrExpr>(node, name, line);
        } else {
            break;
        }
    }
    return node;
}

// En küçük ifade birimleri: sayı, True/False, isim ve parantezli ifade.
ExprPtr Parser::parseAtom() {
    int line = currentLine();
    switch (peek().type) {
        case TokenType::Number: {
            long long value = peek().intValue;
            advance();
            return std::make_shared<IntLit>(value, line);
        }
        case TokenType::KwTrue:
            advance();
            return std::make_shared<BoolLit>(true, line);
        case TokenType::KwFalse:
            advance();
            return std::make_shared<BoolLit>(false, line);
        case TokenType::Name: {
            std::string name = peek().text;
            advance();
            return std::make_shared<NameExpr>(name, line);
        }
        case TokenType::LParen: {
            advance();
            ExprPtr inner = parseExpr();
            expect(TokenType::RParen, "')'");
            return inner;
        }
        default:
            throw InterpreterError("unexpected token at line " + std::to_string(line));
    }
}
