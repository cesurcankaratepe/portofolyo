#ifndef ERROR_H
#define ERROR_H

#include <string>

// Hem sözdizimi hem de çalışma zamanı hatalarında fırlatılan istisna türü.
// İçindeki mesaj, main tarafından "Error: <mesaj>" biçiminde yazdırılır.
struct InterpreterError {
    std::string message;
    explicit InterpreterError(std::string m) : message(std::move(m)) {}
};

#endif
