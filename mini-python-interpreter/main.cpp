#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "error.h"
#include "interpreter.h"
#include "lexer.h"
#include "parser.h"
#include "token.h"

// Giriş noktası. Komut satırından verilen .txt dosyasını okur ve boru hattını
// çalıştırır: lexer -> parser (sözdizimi kontrolü) -> interpreter (çalıştırma).
// Herhangi bir hatada ilk hatada durup tek satır "Error: <açıklama>" yazar.
int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Error: no input file provided" << "\n";
        return 1;
    }

    std::ifstream file(argv[1]);
    if (!file) {
        std::cout << "Error: cannot open file '" << argv[1] << "'" << "\n";
        return 1;
    }

    // Dosyanın tamamını belleğe oku.
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();

    try {
        Lexer lexer(source);
        std::vector<Token> tokens = lexer.tokenize();

        // Parser tüm programı çözer; böylece sözdizimi hataları çalıştırmadan
        // önce yakalanır.
        Parser parser(std::move(tokens));
        std::vector<StmtPtr> program = parser.parse();

        Interpreter interpreter;
        interpreter.run(program);
    } catch (const InterpreterError& error) {
        std::cout << "Error: " << error.message << "\n";
        return 1;
    } catch (const std::exception& error) {
        // Beklenmeyen standart kütüphane hatalarını da aynı biçimde raporla.
        std::cout << "Error: " << error.what() << "\n";
        return 1;
    }

    return 0;
}
