#include <QApplication>
#include <QPushButton>
#include <QStackedWidget>
#include <QListWidget>
#include <QMessageBox>
#include <QInputDialog>
#include <QStatusBar>
#include <QLineEdit>
#include <QHBoxLayout>
#include "Hidrometro.h"
#include "MainWindow.h"
#include "SistemaSMCA.h"

BancoDeDados* BancoDeDados::instance = nullptr;
class JanelaSMCA : public QMainWindow {
    Q_OBJECT
private:
    SistemaFachada sistema;
    std::map<int, std::unique_ptr<::MainWindow>> janelasExternas;
    QStackedWidget *stack;
    QLineEdit *editNome;
    QLabel *lblUserHeader, *lblConsumoValue, *lblRoleTag;
    QListWidget *listaDados;
    // Botões de Ação da Sidebar
    QPushButton *btnAction1, *btnAction2, *btnAction3, *btnAction4, *btnAction5, *btnAction6;
    QTimer *timerMonitor, *timerBilling;
public:
    JanelaSMCA() {
        configurarEstiloModerno();
        inicializarHidrometros(); // Liga os SHAs automaticamente com IDs no título
        stack = new QStackedWidget();

        // --- TELA LOGIN ---
        auto telaLogin = new QWidget();
        auto layLogin = new QVBoxLayout(telaLogin);
        auto cardLogin = new QWidget();
        cardLogin->setObjectName("cardLogin");
        auto layCard = new QVBoxLayout(cardLogin);
        auto title = new QLabel("SMCA");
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

        // --- TELA DASHBOARD (LAYOUT SIDEBAR) ---
        auto telaDash = new QWidget();
        auto layMainDash = new QHBoxLayout(telaDash);

        // Sidebar
        auto sidebar = new QWidget();
        sidebar->setObjectName("sidebar");
        sidebar->setFixedWidth(220);
        auto laySide = new QVBoxLayout(sidebar);

        lblUserHeader = new QLabel("USUÁRIO");
        lblUserHeader->setObjectName("sideUser");
        lblRoleTag = new QLabel("CONVIDADO");
        lblRoleTag->setObjectName("roleTag");
        btnAction1 = new QPushButton("VER FATURAS");      // Cliente
        btnAction2 = new QPushButton("LIMITE DE FLUXO");  // Func/Ger
        btnAction3 = new QPushButton("VINCULAR CLIENTE"); // Func/Ger
        btnAction4 = new QPushButton("TARIFA/CICLO");     // Gerente
        btnAction5 = new QPushButton("LOGS DO SISTEMA");  // Gerente
        btnAction6 = new QPushButton("CADASTRAR EQUIPE"); // Gerente
        auto btnSair = new QPushButton("DESCONECTAR");
        btnSair->setObjectName("btnSair");
        laySide->addWidget(lblUserHeader);
        laySide->addWidget(lblRoleTag);
        laySide->addSpacing(30);
        laySide->addWidget(btnAction1);
        laySide->addWidget(btnAction2);
        laySide->addWidget(btnAction3);
        laySide->addWidget(btnAction4);
        laySide->addWidget(btnAction5);
        laySide->addWidget(btnAction6);
        laySide->addStretch();
        laySide->addWidget(btnSair);

        // Área Central
        auto content = new QWidget();
        auto layContent = new QVBoxLayout(content);
        lblConsumoValue = new QLabel("0.00 m³");
        lblConsumoValue->setObjectName("displayConsumo");
        lblConsumoValue->setAlignment(Qt::AlignCenter);
        listaDados = new QListWidget();
        listaDados->setObjectName("listaDados");
        layContent->addWidget(lblConsumoValue);
        layContent->addWidget(listaDados);
        layMainDash->addWidget(sidebar);
        layMainDash->addWidget(content);
        stack->addWidget(telaLogin);
        stack->addWidget(telaDash);
        setCentralWidget(stack);

        // Timers
        timerMonitor = new QTimer(this);
        connect(timerMonitor, &QTimer::timeout, this, &JanelaSMCA::processarMonitoramento);
        timerBilling = new QTimer(this);
        connect(timerBilling, &QTimer::timeout, this, &JanelaSMCA::gerarFaturasAutomaticas);

        // Sinais
        connect(b1, &QPushButton::clicked, [this](){ logar(1); });
        connect(b2, &QPushButton::clicked, [this](){ logar(2); });
        connect(b3, &QPushButton::clicked, [this](){ logar(3); });
        connect(btnSair, &QPushButton::clicked, [this](){ logout(); });
        connect(btnAction1, &QPushButton::clicked, this, &JanelaSMCA::mostrarContas);
        connect(btnAction2, &QPushButton::clicked, this, &JanelaSMCA::definirFluxo);
        connect(btnAction3, &QPushButton::clicked, this, &JanelaSMCA::vincular);
        connect(btnAction4, &QPushButton::clicked, this, &JanelaSMCA::definirPrecoCiclo);
        connect(btnAction5, &QPushButton::clicked, this, &JanelaSMCA::verAuditoria);
        connect(btnAction6, &QPushButton::clicked, this, &JanelaSMCA::cadastrarFunc);
        setWindowTitle("SMCA - MONITOR DE SHA's");
        resize(950, 650);
    }
    void inicializarHidrometros() {
        for(int i=1; i<=3; i++) {
            janelasExternas[i] = std::make_unique<::MainWindow>();
            janelasExternas[i]->vincularHidrometro(sistema.instanciasHidrometros[i]);
            // IDENTIFICADOR ÚNICO NO TÍTULO
            janelasExternas[i]->setWindowTitle(QString("Hidrômetro SHA #%1").arg(i));
            // Organiza as janelas em escada para não ficarem uma sobre a outra
            janelasExternas[i]->move(50 + (i*40), 50 + (i*40));
            janelasExternas[i]->show();
        }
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

            QLineEdit { background: #0d1117; border: 1px solid #30363d; border-radius: 8px; padding: 12px; color: white; }

            QPushButton {
                background: #21262d; color: #c9d1d9; border: 1px solid #30363d;
                border-radius: 8px; padding: 10px; font-weight: bold; font-size: 11px; margin-bottom: 5px;
            }
            QPushButton:hover { background: #30363d; }
            #btnAdmin { background: #6366F1; color: white; }
            #btnSair { color: #ff7b72; border-color: #ff7b72; margin-top: 15px; }

            QListWidget { background: #0d1117; border: 1px solid #30363d; border-radius: 12px; color: #c9d1d9; }
            QStatusBar { color: #ff7b72; background: #0b0e14; }
        )");
    }
    void logar(int tipo) {
        std::string nome = editNome->text().toStdString();
        if(!sistema.validarLogin(tipo, nome)) {
            QMessageBox::warning(this, "ACESSO NEGADO", "Credenciais inválidas para este setor.");
            return;
        }
        sistema.login(tipo, nome);
        stack->setCurrentIndex(1);
        lblUserHeader->setText(QString::fromStdString(nome).toUpper());
        lblRoleTag->setText(QString::fromStdString(sistema.usuarioLogado->getTipo()));

        // Limpeza de UI
        btnAction1->hide(); btnAction2->hide(); btnAction3->hide();
        btnAction4->hide(); btnAction5->hide(); btnAction6->hide();
        lblConsumoValue->hide();
        listaDados->clear();
        if (tipo == 1) { // Cliente
            btnAction1->show(); lblConsumoValue->show();
            timerMonitor->start(1000);
        } else if (tipo == 2) { // Funcionário
            btnAction2->show(); btnAction3->show();
        } else if (tipo == 3) { // Gerente
            btnAction2->show(); btnAction3->show();
            btnAction4->show(); btnAction5->show(); btnAction6->show();
        }

        timerBilling->start(sistema.intervaloFaturaSegundos * 1000);
    }
    void logout() {
        timerMonitor->stop();
        timerBilling->stop();
        stack->setCurrentIndex(0);
        statusBar()->clearMessage();
    }
    void processarMonitoramento() {
        if(sistema.usuarioLogado && sistema.usuarioLogado->getTipo() == "CLIENTE") {
            int id = sistema.vinculosClientes[sistema.usuarioLogado->nome];
            double v = sistema.instanciasHidrometros[id]->getLeitura();
            lblConsumoValue->setText(QString::number(v, 'f', 2) + " m³");

            static std::map<std::string, double> lastMap;
            double flow = (v - lastMap[sistema.usuarioLogado->nome]) * 60000;
            lastMap[sistema.usuarioLogado->nome] = v;

            if(flow > sistema.limiteFluxoGlobal) {
                lblConsumoValue->setStyleSheet("color: #ff7b72; border: 1px solid #ff7b72; background: #2a1212;");
                statusBar()->showMessage("!!! ALERTA: CONSUMO ANORMAL DETECTADO !!!", 2000);
            } else {
                lblConsumoValue->setStyleSheet("color: #39FF14; border: 1px solid #30363d; background: #0d1117;");
            }
        }
    }
    void gerarFaturasAutomaticas() {
        for (auto const& [nome, cliente] : sistema.clientesMap) {
            int id = sistema.vinculosClientes[nome];
            double leituraAtual = sistema.instanciasHidrometros[id]->getLeitura();
            double consumoNoPeriodo = leituraAtual - cliente->ultimoConsumoFaturado;

            if (consumoNoPeriodo > 0.0001) {
                double valor = consumoNoPeriodo * sistema.precoM3;
                cliente->historicoContas.push_back({ QDateTime::currentDateTime().toString("HH:mm:ss"), consumoNoPeriodo, valor });
                cliente->ultimoConsumoFaturado = leituraAtual;
                BancoDeDados::getInstance()->registrar("Fatura: " + nome + " | Valor: R$ " + std::to_string(valor));
            }
        }
    }
    void definirFluxo() {
        bool ok;
        double val = QInputDialog::getDouble(this, "Ajuste", "Fluxo Máximo (L/min):", sistema.limiteFluxoGlobal, 1, 1000, 1, &ok);
        if(ok) sistema.limiteFluxoGlobal = val;
    }
    void definirPrecoCiclo() {
        bool ok;
        double preco = QInputDialog::getDouble(this, "Tarifa", "Preço por m³ (R$):", sistema.precoM3, 0.1, 1000, 2, &ok);
        if(ok) sistema.precoM3 = preco;
        int ciclo = QInputDialog::getInt(this, "Ciclo", "Faturar a cada (segundos):", sistema.intervaloFaturaSegundos, 5, 3600, 5, &ok);
        if(ok) {
            sistema.intervaloFaturaSegundos = ciclo;
            timerBilling->setInterval(ciclo * 1000);
        }
    }
    void vincular() {
        QString n = QInputDialog::getText(this, "Cadastro", "Nome do Cliente:");
        if(n.isEmpty()) return;
        int id = QInputDialog::getInt(this, "Equipamento", "ID do Hidrômetro (1-3):", 1, 1, 3);
        if(sistema.hidrometrosOcupados.count(id)) { QMessageBox::warning(this, "Erro", "Este Hidrômetro já está em uso!"); return; }

        auto novoCliente = std::make_shared<Cliente>();
        novoCliente->nome = n.toStdString();
        sistema.clientesMap[n.toStdString()] = novoCliente;
        sistema.vinculosClientes[n.toStdString()] = id;
        sistema.hidrometrosOcupados.insert(id);
        BancoDeDados::getInstance()->registrar("Cliente Vinculado: " + n.toStdString() + " ao SHA #" + std::to_string(id));
    }
    void mostrarContas() {
        listaDados->clear();
        auto c = std::static_pointer_cast<Cliente>(sistema.usuarioLogado);
        for(auto const& ct : c->historicoContas)
            listaDados->addItem("DATA: " + ct.periodo + " | CONS: " + QString::number(ct.consumoM3, 'f', 2) + "m³ | TOTAL: R$ " + QString::number(ct.valorReais, 'f', 2));
    }
    void verAuditoria() {
        listaDados->clear();
        for(auto const& l : BancoDeDados::getInstance()->logs) listaDados->addItem(">> LOG: " + QString::fromStdString(l));
    }
    void cadastrarFunc() {
        QString f = QInputDialog::getText(this, "Equipe", "Nome do Novo Funcionário:");
        if(!f.isEmpty()) {
            sistema.funcionariosCadastrados.insert(f.toStdString());
            BancoDeDados::getInstance()->registrar("Novo Funcionário: " + f.toStdString());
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