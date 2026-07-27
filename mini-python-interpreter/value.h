#ifndef VALUE_H
#define VALUE_H

#include <memory>
#include <string>
#include <vector>

// Çalışma zamanında bir değişkenin tutabileceği değer.
// Dilde sadece üç tür var: tam sayı, mantıksal ve liste.
struct Value {
    enum class Type { Int, Bool, List };

    Type type = Type::Int;
    long long intValue = 0;
    bool boolValue = false;
    // Listeler referansla paylaşılır (Python'daki gibi), bu yüzden shared_ptr
    // kullanıyoruz; böylece append gibi işlemler aynı listeyi günceller.
    std::shared_ptr<std::vector<Value>> listValue;

    static Value makeInt(long long v);
    static Value makeBool(bool v);
    static Value makeList();
};

// Bir değerin koşullarda doğru sayılıp sayılmadığını döndürür.
bool isTruthy(const Value& v);

// print ve liste içi gösterim için metin temsilini üretir.
std::string toDisplay(const Value& v);

// Hata mesajlarında kullanılan tür adı ("int", "bool", "list").
std::string typeName(const Value& v);

#endif
