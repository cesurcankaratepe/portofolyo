#include "interpreter.h"

#include <iostream>

#include "error.h"

namespace {

// break ve continue'yu, döngüye kadar yığını çözmek için istisna olarak
// taşıyoruz. while döngüsü bunları yakalar.
struct BreakSignal {};
struct ContinueSignal {};

// int ve bool aritmetik/karşılaştırmada birlikte sayısal kabul edilir.
bool isNumeric(const Value& v) {
    return v.type == Value::Type::Int || v.type == Value::Type::Bool;
}

// Sayısal değeri long long olarak verir (True -> 1, False -> 0).
long long numericValue(const Value& v) {
    if (v.type == Value::Type::Bool) {
        return v.boolValue ? 1 : 0;
    }
    return v.intValue;
}

// İki değerin eşitliğini hesaplar. Sayılar değerlerine göre (1 == True),
// listeler ise eleman eleman karşılaştırılır; tür uyuşmazsa eşit değildir.
bool valuesEqual(const Value& a, const Value& b) {
    if (isNumeric(a) && isNumeric(b)) {
        return numericValue(a) == numericValue(b);
    }
    if (a.type == Value::Type::List && b.type == Value::Type::List) {
        if (a.listValue->size() != b.listValue->size()) {
            return false;
        }
        for (size_t i = 0; i < a.listValue->size(); i++) {
            if (!valuesEqual((*a.listValue)[i], (*b.listValue)[i])) {
                return false;
            }
        }
        return true;
    }
    return false;
}

}  // namespace

// Programı çalıştırır. Döngü dışında break/continue kullanılırsa istisna
// buraya kadar gelir ve anlamlı bir hataya çevrilir.
void Interpreter::run(const std::vector<StmtPtr>& program) {
    try {
        for (const auto& statement : program) {
            execStatement(statement);
        }
    } catch (const BreakSignal&) {
        throw InterpreterError("'break' outside loop");
    } catch (const ContinueSignal&) {
        throw InterpreterError("'continue' outside loop");
    }
}

void Interpreter::execBlock(const std::vector<StmtPtr>& body) {
    for (const auto& statement : body) {
        execStatement(statement);
    }
}

// Tek bir komutu çalıştırır. Komutun türüne göre ilgili alt sınıfa cast edip
// gereken işi yaparız.
void Interpreter::execStatement(const StmtPtr& stmt) {
    switch (stmt->kind) {
        case Stmt::Kind::Assign: {
            const auto* node = static_cast<const AssignStmt*>(stmt.get());
            Value value = eval(node->value);
            assign(node->target, value);
            return;
        }
        case Stmt::Kind::ExprStmt: {
            const auto* node = static_cast<const ExprStmt*>(stmt.get());
            eval(node->expr);  // değeri at, yan etkisi için çalıştır
            return;
        }
        case Stmt::Kind::If: {
            const auto* node = static_cast<const IfStmt*>(stmt.get());
            if (isTruthy(eval(node->condition))) {
                execBlock(node->thenBody);
            } else {
                execBlock(node->elseBody);
            }
            return;
        }
        case Stmt::Kind::While: {
            const auto* node = static_cast<const WhileStmt*>(stmt.get());
            while (isTruthy(eval(node->condition))) {
                try {
                    execBlock(node->body);
                } catch (const ContinueSignal&) {
                    continue;  // sonraki tura geç
                } catch (const BreakSignal&) {
                    break;  // döngüden çık
                }
            }
            return;
        }
        case Stmt::Kind::Break:
            throw BreakSignal{};
        case Stmt::Kind::Continue:
            throw ContinueSignal{};
        case Stmt::Kind::Pass:
            return;  // hiçbir şey yapma
    }
}

// Bir hedefe değer atar. Hedef ya değişken adı ya da liste elemanıdır.
void Interpreter::assign(const ExprPtr& target, const Value& value) {
    if (target->kind == Expr::Kind::Name) {
        const auto* name = static_cast<const NameExpr*>(target.get());
        variables[name->name] = value;
        return;
    }

    // Liste elemanına atama: nums[i] = value
    const auto* index = static_cast<const IndexExpr*>(target.get());
    Value container = eval(index->object);
    if (container.type != Value::Type::List) {
        throw InterpreterError("'" + typeName(container) + "' object does not support item assignment");
    }
    Value position = eval(index->index);
    if (!isNumeric(position)) {
        throw InterpreterError("list indices must be integers");
    }
    long long size = static_cast<long long>(container.listValue->size());
    long long k = numericValue(position);
    if (k < 0) {
        k += size;  // negatif indeks sondan sayar
    }
    if (k < 0 || k >= size) {
        throw InterpreterError("list index out of range");
    }
    (*container.listValue)[static_cast<size_t>(k)] = value;
}

// Bir ifadeyi değerlendirip sonucunu döndürür.
Value Interpreter::eval(const ExprPtr& expr) {
    switch (expr->kind) {
        case Expr::Kind::IntLit:
            return Value::makeInt(static_cast<const IntLit*>(expr.get())->value);
        case Expr::Kind::BoolLit:
            return Value::makeBool(static_cast<const BoolLit*>(expr.get())->value);
        case Expr::Kind::Name: {
            const auto* node = static_cast<const NameExpr*>(expr.get());
            auto it = variables.find(node->name);
            if (it == variables.end()) {
                throw InterpreterError("name '" + node->name + "' is not defined");
            }
            return it->second;
        }
        case Expr::Kind::Unary: {
            const auto* node = static_cast<const UnaryExpr*>(expr.get());
            if (node->op == "not") {
                return Value::makeBool(!isTruthy(eval(node->operand)));
            }
            Value operand = eval(node->operand);
            if (!isNumeric(operand)) {
                throw InterpreterError("bad operand type for unary " + node->op + ": '" +
                                       typeName(operand) + "'");
            }
            long long v = numericValue(operand);
            return Value::makeInt(node->op == "-" ? -v : v);
        }
        case Expr::Kind::Binary: {
            const auto* node = static_cast<const BinaryExpr*>(expr.get());
            return evalBinary(node->op, eval(node->left), eval(node->right));
        }
        case Expr::Kind::Compare: {
            const auto* node = static_cast<const CompareExpr*>(expr.get());
            return evalCompare(node->op, eval(node->left), eval(node->right));
        }
        case Expr::Kind::BoolOp: {
            // Kısa devre: "and"de ilk operand yanlışsa, "or"da ilk operand
            // doğruysa ikinci operand hiç değerlendirilmez.
            const auto* node = static_cast<const BoolOpExpr*>(expr.get());
            Value left = eval(node->left);
            if (node->op == "and") {
                if (!isTruthy(left)) {
                    return left;
                }
                return eval(node->right);
            }
            if (isTruthy(left)) {
                return left;
            }
            return eval(node->right);
        }
        case Expr::Kind::Call:
            return evalCall(static_cast<const CallExpr*>(expr.get()));
        case Expr::Kind::Index: {
            const auto* node = static_cast<const IndexExpr*>(expr.get());
            Value container = eval(node->object);
            if (container.type != Value::Type::List) {
                throw InterpreterError("'" + typeName(container) + "' object is not subscriptable");
            }
            Value position = eval(node->index);
            if (!isNumeric(position)) {
                throw InterpreterError("list indices must be integers");
            }
            long long size = static_cast<long long>(container.listValue->size());
            long long k = numericValue(position);
            if (k < 0) {
                k += size;
            }
            if (k < 0 || k >= size) {
                throw InterpreterError("list index out of range");
            }
            return (*container.listValue)[static_cast<size_t>(k)];
        }
        case Expr::Kind::Attr:
            // ".ad" yalnızca bir çağrının parçası olarak anlamlıdır (nums.append).
            throw InterpreterError("attribute access is only valid in a method call");
    }
    return Value::makeInt(0);
}

// Aritmetik işlemler. Tüm sonuçlar tam sayıdır; dilde kayan nokta yoktur.
Value Interpreter::evalBinary(const std::string& op, const Value& a, const Value& b) {
    if (!isNumeric(a) || !isNumeric(b)) {
        throw InterpreterError("unsupported operand type(s) for " + op + ": '" + typeName(a) +
                               "' and '" + typeName(b) + "'");
    }

    long long x = numericValue(a);
    long long y = numericValue(b);

    if (op == "+") {
        return Value::makeInt(x + y);
    }
    if (op == "-") {
        return Value::makeInt(x - y);
    }
    if (op == "*") {
        return Value::makeInt(x * y);
    }
    if (op == "/" || op == "//") {
        // Kayan nokta olmadığı için '/' de tam sayı (taban) bölmesi yapar.
        if (y == 0) {
            throw InterpreterError("division by zero");
        }
        long long quotient = x / y;
        long long remainder = x % y;
        // C++ sıfıra doğru yuvarlar; Python gibi tabana yuvarlamak için düzelt.
        if (remainder != 0 && ((remainder < 0) != (y < 0))) {
            quotient -= 1;
        }
        return Value::makeInt(quotient);
    }
    if (op == "%") {
        if (y == 0) {
            throw InterpreterError("modulo by zero");
        }
        long long remainder = x % y;
        // Kalanın işareti, Python'daki gibi bölenin işaretine uyar.
        if (remainder != 0 && ((remainder < 0) != (y < 0))) {
            remainder += y;
        }
        return Value::makeInt(remainder);
    }

    throw InterpreterError("unknown operator " + op);
}

// Karşılaştırma işlemleri; sonuç her zaman bool'dur.
Value Interpreter::evalCompare(const std::string& op, const Value& a, const Value& b) {
    if (op == "==") {
        return Value::makeBool(valuesEqual(a, b));
    }
    if (op == "!=") {
        return Value::makeBool(!valuesEqual(a, b));
    }

    // <, >, <=, >= yalnızca sayısal değerler arasında tanımlı.
    if (!isNumeric(a) || !isNumeric(b)) {
        throw InterpreterError("'" + op + "' not supported between '" + typeName(a) + "' and '" +
                               typeName(b) + "'");
    }

    long long x = numericValue(a);
    long long y = numericValue(b);
    if (op == "<") {
        return Value::makeBool(x < y);
    }
    if (op == "<=") {
        return Value::makeBool(x <= y);
    }
    if (op == ">") {
        return Value::makeBool(x > y);
    }
    if (op == ">=") {
        return Value::makeBool(x >= y);
    }

    throw InterpreterError("unknown comparison " + op);
}

// Çağrıları yürütür: hem metot çağrıları (nums.append) hem de yerleşik
// fonksiyonlar (print, list, len) burada ele alınır.
Value Interpreter::evalCall(const CallExpr* call) {
    // Metot çağrısı: nesne.metot(...)
    if (call->callee->kind == Expr::Kind::Attr) {
        const auto* attr = static_cast<const AttrExpr*>(call->callee.get());
        Value object = eval(attr->object);

        if (attr->name == "append") {
            if (object.type != Value::Type::List) {
                throw InterpreterError("'" + typeName(object) + "' object has no attribute 'append'");
            }
            if (call->args.size() != 1) {
                throw InterpreterError("append() takes exactly one argument");
            }
            // listValue paylaşılan bir işaretçi olduğu için değişiklik kalıcıdır.
            object.listValue->push_back(eval(call->args[0]));
            return Value::makeInt(0);
        }

        throw InterpreterError("'" + typeName(object) + "' object has no attribute '" + attr->name + "'");
    }

    // Yerleşik fonksiyon çağrısı: ad(...)
    if (call->callee->kind == Expr::Kind::Name) {
        const std::string& name = static_cast<const NameExpr*>(call->callee.get())->name;

        if (name == "print") {
            // Argümanları aralarına boşluk koyarak yaz, sonuna satır sonu ekle.
            std::string output;
            for (size_t i = 0; i < call->args.size(); i++) {
                if (i > 0) {
                    output += " ";
                }
                output += toDisplay(eval(call->args[i]));
            }
            std::cout << output << "\n";
            return Value::makeInt(0);
        }

        if (name == "list") {
            if (call->args.empty()) {
                return Value::makeList();  // boş liste
            }
            if (call->args.size() == 1) {
                // Var olan bir listenin kopyasını üret.
                Value source = eval(call->args[0]);
                if (source.type != Value::Type::List) {
                    throw InterpreterError("list() argument must be a list");
                }
                Value copy = Value::makeList();
                *copy.listValue = *source.listValue;
                return copy;
            }
            throw InterpreterError("list() takes at most one argument");
        }

        if (name == "len") {
            if (call->args.size() != 1) {
                throw InterpreterError("len() takes exactly one argument");
            }
            Value value = eval(call->args[0]);
            if (value.type != Value::Type::List) {
                throw InterpreterError("object of type '" + typeName(value) + "' has no len()");
            }
            return Value::makeInt(static_cast<long long>(value.listValue->size()));
        }

        // Tanımlı bir değişken çağrılmaya çalışılıyorsa o çağrılabilir değildir.
        if (variables.count(name)) {
            throw InterpreterError("'" + typeName(variables[name]) + "' object is not callable");
        }
        throw InterpreterError("name '" + name + "' is not defined");
    }

    throw InterpreterError("object is not callable");
}
