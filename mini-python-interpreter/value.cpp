#include "value.h"

Value Value::makeInt(long long v) {
    Value result;
    result.type = Type::Int;
    result.intValue = v;
    return result;
}

Value Value::makeBool(bool v) {
    Value result;
    result.type = Type::Bool;
    result.boolValue = v;
    return result;
}

Value Value::makeList() {
    Value result;
    result.type = Type::List;
    result.listValue = std::make_shared<std::vector<Value>>();
    return result;
}

bool isTruthy(const Value& v) {
    switch (v.type) {
        case Value::Type::Int:
            // 0 yanlış, sıfırdan farklı her sayı doğru kabul edilir.
            return v.intValue != 0;
        case Value::Type::Bool:
            return v.boolValue;
        case Value::Type::List:
            // Boş liste yanlış, dolu liste doğrudur.
            return !v.listValue->empty();
    }
    return false;
}

std::string toDisplay(const Value& v) {
    switch (v.type) {
        case Value::Type::Int:
            return std::to_string(v.intValue);
        case Value::Type::Bool:
            return v.boolValue ? "True" : "False";
        case Value::Type::List: {
            // Listeyi "[a, b, c]" biçiminde, elemanları arasına virgül koyarak yaz.
            std::string out = "[";
            for (size_t i = 0; i < v.listValue->size(); i++) {
                if (i > 0) {
                    out += ", ";
                }
                out += toDisplay((*v.listValue)[i]);
            }
            out += "]";
            return out;
        }
    }
    return "";
}

std::string typeName(const Value& v) {
    switch (v.type) {
        case Value::Type::Int:
            return "int";
        case Value::Type::Bool:
            return "bool";
        case Value::Type::List:
            return "list";
    }
    return "object";
}
