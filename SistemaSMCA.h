#ifndef SISTEMASMCA_H
#define SISTEMASMCA_H

#include <vector>
#include <string>
#include <map>
#include <memory>
#include <set>
#include <QDateTime>
#include "Hidrometro.h"

struct ContaAgua {
    QString periodo;
    double consumoM3;
    double valorReais;
};

class BancoDeDados {
    static BancoDeDados* instance;
public:
    std::vector<std::string> logs;
    static BancoDeDados* getInstance() { if (!instance) instance = new BancoDeDados(); return instance; }
    void registrar(std::string m) { logs.push_back(m); }
};

class Usuario {
public:
    std::string nome;
    virtual std::string getTipo() = 0;
    virtual ~Usuario() {}
};

class Cliente : public Usuario {
public:
    std::string getTipo() override { return "CLIENTE"; }
    std::vector<ContaAgua> historicoContas;
    double ultimoConsumoFaturado = 0.0;
};

class Funcionario : public Usuario { public: std::string getTipo() override { return "FUNCIONARIO"; } };
class Gerente : public Usuario { public: std::string getTipo() override { return "GERENTE"; } };

class SistemaFachada {
public:
    std::shared_ptr<Usuario> usuarioLogado;
    std::map<std::string, std::shared_ptr<Cliente>> clientesMap;
    std::map<std::string, int> vinculosClientes;
    std::set<std::string> funcionariosCadastrados;
    std::set<int> hidrometrosOcupados;
    std::map<int, std::shared_ptr<Hidrometro>> instanciasHidrometros;

    double limiteFluxoGlobal = 10.0;
    double precoM3 = 5.50;
    int intervaloFaturaSegundos = 30; // Reduzi para 30s para a demo ficar mais dinâmica

    SistemaFachada() {
        for(int i = 1; i <= 3; i++) instanciasHidrometros[i] = std::make_shared<Hidrometro>();
    }

    bool validarLogin(int tipo, std::string nome) {
        if (tipo == 3) return true;
        if (tipo == 2) return funcionariosCadastrados.count(nome) > 0;
        if (tipo == 1) return vinculosClientes.count(nome) > 0;
        return false;
    }

    void login(int tipo, std::string nome) {
        if (tipo == 1) usuarioLogado = clientesMap[nome];
        else if (tipo == 2) usuarioLogado = std::make_shared<Funcionario>();
        else usuarioLogado = std::make_shared<Gerente>();
        usuarioLogado->nome = nome;
    }
};
#endif