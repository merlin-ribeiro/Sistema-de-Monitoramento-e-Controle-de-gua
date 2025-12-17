#include <QApplication>
#include <QPushButton>
#include <QStackedWidget>
#include <QListWidget>
#include <QMessageBox>
#include <QInputDialog>
#include <QStatusBar>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QDateTime>
#include <map>
#include <memory>
#include "Hidrometro.h"
#include "MainWindow.h"
#include "SistemaSMCA.h"

// Inicialização do Singleton do Banco de Dados
BancoDeDados* BancoDeDados::instance = nullptr;

class JanelaSMCA : public QMainWindow {
    Q_OBJECT
private:
    SistemaFachada sistema;
    int proximoID = 1;
    std::map<int, std::unique_ptr<::MainWindow>> janelasHidrometros;

    QStackedWidget *stack;
    QLineEdit *editNome;
    QLabel *lblUserHeader, *lblConsumoValue, *lblRoleTag;
    QListWidget *listaDados;

    // Botões da Interface
    QPushButton *btnAction1, *btnAction2, *btnAction3, *btnAction4, *btnAction5, *btnAction6, *btnCriarSHA;
    QTimer *timerMonitor, *timerBilling;

    // Armazenamento para cálculo de fluxo (Alerta de Consumo Excessivo)
    std::map<std::string, double> ultimaLeituraMap;

public:
    JanelaSMCA() {
        configurarEstiloModerno();
        stack = new QStackedWidget();

        // --- TELA DE LOGIN ---
        auto telaLogin = new QWidget();
        auto layLogin = new QVBoxLayout(telaLogin);
        auto cardLogin = new QWidget();
        cardLogin->setObjectName("cardLogin");
        auto layCard = new QVBoxLayout(cardLogin);

        auto title = new QLabel("SMCA v1.2");
        title->setObjectName("mainTitle");

        editNome = new QLineEdit();
        editNome->setPlaceholderText("Nome do Usuário");

        auto b1 = new QPushButton("ACESSO CLIENTE");
        auto b2 = new QPushButton("LOGIN FUNCIONÁRIO");
        auto b3 = new QPushButton("PAINEL GERENTE");
        b3->setObjectName("btnAdmin");

        layCard->addWidget(title, 0, Qt::AlignCenter);
        layCard->addSpacing(20);
        layCard->addWidget(editNome);
        layCard->addWidget(b1);
        layCard->addWidget(b2);
        layCard->addWidget(b3);

        layLogin->addStretch();
        layLogin->addWidget(cardLogin, 0, Qt::AlignCenter);
        layLogin->addStretch();

        // --- TELA DASHBOARD (SIDEBAR) ---
        auto telaDash = new QWidget();
        auto layMainDash = new QHBoxLayout(telaDash);

        auto sidebar = new QWidget();
        sidebar->setObjectName("sidebar");
        sidebar->setFixedWidth(220);
        auto laySide = new QVBoxLayout(sidebar);

        lblUserHeader = new QLabel("USUÁRIO");
        lblUserHeader->setObjectName("sideUser");
        lblRoleTag = new QLabel("CONVIDADO");
        lblRoleTag->setObjectName("roleTag");

        btnAction1 = new QPushButton("VER FATURAS");
        btnAction2 = new QPushButton("LIMITE DE FLUXO");
        btnAction3 = new QPushButton("VINCULAR CLIENTE");
        btnAction4 = new QPushButton("TARIFA/CICLO");
        btnAction5 = new QPushButton("LOGS DO SISTEMA");
        btnAction6 = new QPushButton("CADASTRAR EQUIPE");

        btnCriarSHA = new QPushButton("+ ADICIONAR SHA");
        btnCriarSHA->setObjectName("btnCriar");

        auto btnSair = new QPushButton("DESCONECTAR");
        btnSair->setObjectName("btnSair");

        laySide->addWidget(lblUserHeader);
        laySide->addWidget(lblRoleTag);
        laySide->addSpacing(20);
        laySide->addWidget(btnCriarSHA);
        laySide->addSpacing(10);
        laySide->addWidget(btnAction1);
        laySide->addWidget(btnAction2);
        laySide->addWidget(btnAction3);
        laySide->addWidget(btnAction4);
        laySide->addWidget(btnAction5);
        laySide->addWidget(btnAction6);
        laySide->addStretch();
        laySide->addWidget(btnSair);

        auto content = new QWidget();
        auto layContent = new QVBoxLayout(content);
        lblConsumoValue = new QLabel("0.00 m³");
        lblConsumoValue->setObjectName("displayConsumo");
        lblConsumoValue->setAlignment(Qt::AlignCenter);

        listaDados = new QListWidget();
        listaDados->setObjectName("listaDados");
        listaDados->hide();

        layContent->addWidget(lblConsumoValue);
        layContent->addWidget(listaDados);

        layMainDash->addWidget(sidebar);
        layMainDash->addWidget(content);

        stack->addWidget(telaLogin);
        stack->addWidget(telaDash);
        setCentralWidget(stack);

        timerMonitor = new QTimer(this);
        connect(timerMonitor, &QTimer::timeout, this, &JanelaSMCA::processarMonitoramento);
        timerBilling = new QTimer(this);
        connect(timerBilling, &QTimer::timeout, this, &JanelaSMCA::gerarFaturasAutomaticas);

        connect(b1, &QPushButton::clicked, [this](){ logar(1); });
        connect(b2, &QPushButton::clicked, [this](){ logar(2); });
        connect(b3, &QPushButton::clicked, [this](){ logar(3); });
        connect(btnSair, &QPushButton::clicked, this, &JanelaSMCA::logout);
        connect(btnCriarSHA, &QPushButton::clicked, this, &JanelaSMCA::criarNovaInstanciaSHA);

        connect(btnAction1, &QPushButton::clicked, this, &JanelaSMCA::mostrarContas);
        connect(btnAction2, &QPushButton::clicked, this, &JanelaSMCA::definirFluxo);
        connect(btnAction3, &QPushButton::clicked, this, &JanelaSMCA::vincular);
        connect(btnAction4, &QPushButton::clicked, this, &JanelaSMCA::definirPrecoCiclo);
        connect(btnAction5, &QPushButton::clicked, this, &JanelaSMCA::verAuditoria);
        connect(btnAction6, &QPushButton::clicked, this, &JanelaSMCA::cadastrarFunc);

        inicializarHidrometros();
        setWindowTitle("SMCA - SISTEMA DE GESTÃO");
        resize(1000, 700);
    }

    void criarNovaInstanciaSHA() {
        int id = proximoID++;
        sistema.instanciasHidrometros[id] = std::make_shared<Hidrometro>();
        janelasHidrometros[id] = std::make_unique<::MainWindow>();
        janelasHidrometros[id]->vincularHidrometro(sistema.instanciasHidrometros[id]);
        janelasHidrometros[id]->setWindowTitle(QString("Hidrômetro SHA #%1").arg(id));
        janelasHidrometros[id]->move(100 + (id * 30), 100 + (id * 30));
        janelasHidrometros[id]->show();
        BancoDeDados::getInstance()->registrar("Sistema: SHA #" + std::to_string(id) + " ativado.");
    }

    void inicializarHidrometros() {
        // Inicializa com apenas 1 instância como solicitado
        for(int i = 0; i < 1; i++) criarNovaInstanciaSHA();
    }

    void configurarEstiloModerno() {
        this->setStyleSheet(R"(
            QMainWindow { background-color: #0b0e14; }
            #cardLogin { background: #161b22; border: 1px solid #30363d; border-radius: 20px; padding: 40px; }
            #mainTitle { font-size: 32px; font-weight: bold; color: #58a6ff; }
            #sidebar { background: #161b22; border-right: 1px solid #30363d; padding: 15px; }
            #sideUser { color: white; font-size: 16px; font-weight: bold; }
            #roleTag { color: #8b949e; font-size: 11px; background: #21262d; padding: 3px; border-radius: 4px; }
            #displayConsumo {
                font-size: 60px; font-weight: 800; color: #39FF14;
                background: #0d1117; border-radius: 15px; margin: 10px; padding: 20px;
                border: 1px solid #30363d; font-family: 'Consolas';
            }
            QPushButton {
                background: #21262d; color: #c9d1d9; border: 1px solid #30363d;
                border-radius: 8px; padding: 10px; font-weight: bold; font-size: 11px; margin-bottom: 5px;
            }
            QPushButton:hover { background: #30363d; }
            #btnAdmin { background: #6366F1; color: white; }
            #btnCriar { background: #238636; color: white; border: none; }
            #btnCriar:hover { background: #2ea043; }
            #btnSair { color: #ff7b72; border-color: #ff7b72; margin-top: 15px; }
            QLineEdit { background: #0d1117; border: 1px solid #30363d; border-radius: 8px; padding: 12px; color: white; }
            QListWidget { background: #0d1117; border: 1px solid #30363d; border-radius: 12px; color: #c9d1d9; }
        )");
    }

    void logar(int tipo) {
        std::string nome = editNome->text().toStdString();
        if(!sistema.validarLogin(tipo, nome)) {
            QMessageBox::warning(this, "NEGADO", "Usuário não autorizado.");
            return;
        }
        sistema.login(tipo, nome);
        stack->setCurrentIndex(1);
        lblUserHeader->setText(QString::fromStdString(nome).toUpper());
        lblRoleTag->setText(QString::fromStdString(sistema.usuarioLogado->getTipo()));

        btnAction1->hide(); btnAction2->hide(); btnAction3->hide();
        btnAction4->hide(); btnAction5->hide(); btnAction6->hide();
        btnCriarSHA->hide();
        lblConsumoValue->hide();
        listaDados->clear();
        listaDados->hide();

        if (tipo == 1) { // Cliente
            btnAction1->show();
            lblConsumoValue->show();
            timerMonitor->start(1000);
        } else { // Staff/Gerente
            btnAction2->show(); btnAction3->show();
            btnCriarSHA->show();
            if(tipo == 3) { btnAction4->show(); btnAction5->show(); btnAction6->show(); }
        }
        timerBilling->start(sistema.intervaloFaturaSegundos * 1000);
    }

    void logout() {
        timerMonitor->stop();
        timerBilling->stop();
        listaDados->clear();
        listaDados->hide();
        stack->setCurrentIndex(0);
        statusBar()->clearMessage();
    }

    void processarMonitoramento() {
        if(sistema.usuarioLogado && sistema.usuarioLogado->getTipo() == "CLIENTE") {
            int id = sistema.vinculosClientes[sistema.usuarioLogado->nome];
            if(sistema.instanciasHidrometros.count(id)) {
                double v = sistema.instanciasHidrometros[id]->getLeitura();
                lblConsumoValue->setText(QString::number(v, 'f', 2) + " m³");

                // Cálculo do Alerta
                double leituraAnterior = ultimaLeituraMap[sistema.usuarioLogado->nome];
                double diferenca = v - leituraAnterior;
                double fluxoLmin = (diferenca * 1000.0) * 60.0; // Converte para Litros por Minuto

                ultimaLeituraMap[sistema.usuarioLogado->nome] = v;

                if(fluxoLmin > sistema.limiteFluxoGlobal && leituraAnterior > 0.00001) {
                    lblConsumoValue->setStyleSheet("color: #ff7b72; border: 2px solid #ff7b72; background: #2a1212; border-radius: 15px;");
                    statusBar()->showMessage("!!! ALERTA: FLUXO ACIMA DO LIMITE !!!", 2000);
                } else {
                    lblConsumoValue->setStyleSheet("color: #39FF14; border: 1px solid #30363d; background: #0d1117; border-radius: 15px;");
                }
            }
        }
    }

    void gerarFaturasAutomaticas() {
        for (auto const& [nome, cliente] : sistema.clientesMap) {
            int id = sistema.vinculosClientes[nome];
            if(sistema.instanciasHidrometros.count(id)) {
                double atual = sistema.instanciasHidrometros[id]->getLeitura();
                double cons = atual - cliente->ultimoConsumoFaturado;
                if (cons > 0.0001) {
                    double valor = cons * sistema.precoM3;
                    cliente->historicoContas.push_back({ QDateTime::currentDateTime().toString("HH:mm:ss"), cons, valor });
                    cliente->ultimoConsumoFaturado = atual;
                    BancoDeDados::getInstance()->registrar("Auto-Fatura: " + nome + " | Valor: R$ " + std::to_string(valor));
                }
            }
        }
    }

    void mostrarContas() {
        listaDados->clear();
        listaDados->show();
        auto c = std::static_pointer_cast<Cliente>(sistema.usuarioLogado);
        for(auto const& ct : c->historicoContas)
            listaDados->addItem("DATA: " + ct.periodo + " | CONSUMO: " + QString::number(ct.consumoM3, 'f', 2) + "m³ | TOTAL: R$ " + QString::number(ct.valorReais, 'f', 2));
    }

    void verAuditoria() {
        listaDados->clear();
        listaDados->show();
        for(auto const& l : BancoDeDados::getInstance()->logs)
            listaDados->addItem(">> " + QString::fromStdString(l));
    }

    void vincular() {
        QString n = QInputDialog::getText(this, "Cadastro", "Nome do Cliente:");
        if(n.isEmpty()) return;
        bool ok;
        int maxID = proximoID - 1;
        int id = QInputDialog::getInt(this, "Equipamento", QString("ID do SHA (1-%1):").arg(maxID), 1, 1, maxID, 1, &ok);
        if(ok) {
            if(sistema.hidrometrosOcupados.count(id)) { QMessageBox::warning(this, "Erro", "SHA já ocupado."); return; }
            auto novo = std::make_shared<Cliente>();
            novo->nome = n.toStdString();
            sistema.clientesMap[n.toStdString()] = novo;
            sistema.vinculosClientes[n.toStdString()] = id;
            sistema.hidrometrosOcupados.insert(id);
            BancoDeDados::getInstance()->registrar("Vinculo: " + n.toStdString() + " -> SHA #" + std::to_string(id));
        }
    }

    void definirFluxo() {
        bool ok;
        double val = QInputDialog::getDouble(this, "Fluxo", "Limite (L/min):", sistema.limiteFluxoGlobal, 1, 1000, 1, &ok);
        if(ok) sistema.limiteFluxoGlobal = val;
    }

    // --- FUNÇÃO CORRIGIDA: ABRE TARIFA E DEPOIS CICLO ---
    void definirPrecoCiclo() {
        bool ok;
        // 1. Pergunta a Tarifa
        double p = QInputDialog::getDouble(this, "Configuração", "Novo Preço por m³ (R$):", sistema.precoM3, 0.1, 1000, 2, &ok);
        if(ok) {
            sistema.precoM3 = p;

            // 2. Pergunta o Ciclo (Só abre se o primeiro der OK)
            int ciclo = QInputDialog::getInt(this, "Configuração", "Intervalo de Cobrança (segundos):",
                                             sistema.intervaloFaturaSegundos, 5, 3600, 1, &ok);
            if(ok) {
                sistema.intervaloFaturaSegundos = ciclo;
                timerBilling->setInterval(ciclo * 1000); // Aplica a mudança na hora!
                BancoDeDados::getInstance()->registrar("Ajuste: Tarifa R$" + std::to_string(p) + " | Ciclo " + std::to_string(ciclo) + "s");
                QMessageBox::information(this, "Sucesso", "Novos parâmetros aplicados com sucesso.");
            }
        }
    }

    void cadastrarFunc() {
        QString f = QInputDialog::getText(this, "Equipe", "Nome do Funcionário:");
        if(!f.isEmpty()) {
            sistema.funcionariosCadastrados.insert(f.toStdString());
            BancoDeDados::getInstance()->registrar("RH: Novo funcionário - " + f.toStdString());
        }
    }
};

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    JanelaSMCA w;
    w.show();
    return a.exec();
}
#include "main.moc"