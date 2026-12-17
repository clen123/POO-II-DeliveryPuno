#pragma once
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

// Lectura / escritura de archivos .bin propios de la aplicacion (sin depender de Qt).
// Formato: cabecera "DPUN" + version (uint32), luego los datos. Enteros y doubles en little-endian;
// los textos se guardan como UTF-8 precedidos de su longitud (uint32).
namespace binario {

const char MAGIA[4] = {'D', 'P', 'U', 'N'};
const uint32_t VERSION = 1;

inline std::filesystem::path ruta(const std::string& _utf8) { return std::filesystem::u8path(_utf8); }

class Escritor {
    std::ofstream sal;
    bool bien = true;
public:
    // Crea la carpeta si no existe y abre el archivo (se reemplaza completo)
    explicit Escritor(const std::string& _archivo) {
        std::error_code ec;
        std::filesystem::create_directories(ruta(_archivo).parent_path(), ec);
        sal.open(ruta(_archivo), std::ios::binary | std::ios::trunc);
        bien = sal.is_open();
        if (bien) {
            sal.write(MAGIA, 4);
            u32(VERSION);
        }
    }
    void u8(uint8_t _v) { sal.put(static_cast<char>(_v)); }
    void u32(uint32_t _v) {
        char b[4];
        for (int i = 0; i < 4; i++) b[i] = static_cast<char>((_v >> (8 * i)) & 0xFF);
        sal.write(b, 4);
    }
    void i32(int32_t _v) { u32(static_cast<uint32_t>(_v)); }
    void f64(double _v) {
        uint64_t x;
        std::memcpy(&x, &_v, 8);
        char b[8];
        for (int i = 0; i < 8; i++) b[i] = static_cast<char>((x >> (8 * i)) & 0xFF);
        sal.write(b, 8);
    }
    void texto(const std::string& _s) {
        u32(static_cast<uint32_t>(_s.size()));
        sal.write(_s.data(), static_cast<std::streamsize>(_s.size()));
    }
    bool ok() { return bien && sal.good(); }
    bool cerrar() {
        sal.flush();
        const bool r = bien && sal.good();
        sal.close();
        return r;
    }
};

class Lector {
    std::ifstream ent;
    bool bien = true;
public:
    explicit Lector(const std::string& _archivo) {
        ent.open(ruta(_archivo), std::ios::binary);
        bien = ent.is_open();
        if (bien) {
            char m[4];
            ent.read(m, 4);
            if (!ent || std::memcmp(m, MAGIA, 4) != 0 || u32() != VERSION) bien = false;
        }
    }
    uint8_t u8() {
        char c = 0;
        ent.get(c);
        if (!ent) bien = false;
        return static_cast<uint8_t>(c);
    }
    uint32_t u32() {
        unsigned char b[4] = {0, 0, 0, 0};
        ent.read(reinterpret_cast<char*>(b), 4);
        if (!ent) bien = false;
        uint32_t v = 0;
        for (int i = 0; i < 4; i++) v |= static_cast<uint32_t>(b[i]) << (8 * i);
        return v;
    }
    int32_t i32() { return static_cast<int32_t>(u32()); }
    double f64() {
        unsigned char b[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        ent.read(reinterpret_cast<char*>(b), 8);
        if (!ent) bien = false;
        uint64_t x = 0;
        for (int i = 0; i < 8; i++) x |= static_cast<uint64_t>(b[i]) << (8 * i);
        double v;
        std::memcpy(&v, &x, 8);
        return v;
    }
    std::string texto() {
        const uint32_t n = u32();
        if (!bien || n > 16u * 1024u * 1024u) {
            bien = false;
            return std::string();
        }
        std::string s(n, '\0');
        if (n > 0) ent.read(&s[0], static_cast<std::streamsize>(n));
        if (!ent) bien = false;
        return s;
    }
    // Cantidad de registros: se rechaza un numero absurdo (archivo danado)
    uint32_t cantidad() {
        const uint32_t n = u32();
        if (n > 10000000u) bien = false;
        return bien ? n : 0;
    }
    bool ok() const { return bien; }
};

}  // namespace binario
