#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>

// Números de ajuste editáveis pelo site e salvos na NVS (molde: Fuego, do Giovanni).
//
// Para tornar um número editável, troque a linha dele:
//     static constexpr int VEL_BUSCA_GIRO = 65;
// por:
//     static inline Parametro VEL_BUSCA_GIRO{"Busca", "Giro da busca (%)", "vel_giro", 65, 0, 100};
// (fora de classe, sem o static: inline Parametro X{...};)
//
// Os campos são: grupo e nome que aparecem no site, chave na NVS (até 15
// caracteres, única no robô), valor padrão, mínimo e máximo. O código que usa
// o número não muda. Só no printf escreva X.valor(), não X. Fora de classe,
// nunca ponha static na frente: cada .cpp ganharia uma cópia, e o site
// mudaria a errada.
//
// O padrão é o valor do código. A NVS só guarda o que está diferente dele:
// voltar ao padrão apaga a chave, e aí uma mudança no código volta a valer.
// Um valor salvo vale mais que o do código.

class Parametro {
  public:
    static constexpr size_t TAMANHO_MAX_CHAVE = 15; // limite da NVS

    Parametro(const char *grupo, const char *nome, const char *chave, int padrao, int minimo, int maximo)
        : _grupo(grupo), _nome(nome), _chave(chave), _padrao(padrao), _minimo(minimo), _maximo(maximo), _valor(padrao),
          _valorSalvo(padrao) {
        registrar();
    }

    // Um parâmetro é uma variável única do firmware: copiar criaria uma
    // segunda, desligada do site. Sem cópia, o printf("%d", X) também não
    // compila (precisa ser X.valor()), em vez de imprimir lixo.
    Parametro(const Parametro &) = delete;
    Parametro &operator=(const Parametro &) = delete;

    operator int() const {
        return _valor;
    }
    int valor() const {
        return _valor;
    }

    // Para objeto que guarda o número e é criado antes do setup() (um sensor
    // global, por exemplo): ele lê sempre o valor atual, inclusive o que veio
    // da NVS e o que o site mudar. Nunca copie o valor num construtor desses:
    // a cópia fica com o padrão, porque a NVS só é lida no setup().
    const int &referencia() const {
        return _valor;
    }

    const char *grupo() const {
        return _grupo;
    }
    const char *nome() const {
        return _nome;
    }
    const char *chave() const {
        return _chave;
    }
    int padrao() const {
        return _padrao;
    }
    int minimo() const {
        return _minimo;
    }
    int maximo() const {
        return _maximo;
    }
    // Valor que está na NVS (ou o padrão, se não há nada salvo). Diferente
    // de valor() = mudado pelo site e ainda não salvo.
    int valorSalvo() const {
        return _valorSalvo;
    }

    // Recusa valor fora da faixa, em vez de cortar: quem mandou precisa saber.
    bool definir(int novo) {
        if(novo < _minimo || novo > _maximo) {
            return false;
        }
        _valor = novo;
        return true;
    }

    void restaurarPadrao() {
        _valor = _padrao;
    }

    // Lista de todos os parâmetros do firmware, em ordem de grupo e nome.
    static Parametro *primeiro() {
        return _primeiro;
    }
    Parametro *proximo() const {
        return _proximo;
    }

    static Parametro *buscar(const char *chave) {
        for(Parametro *p = _primeiro; p != nullptr; p = p->_proximo) {
            if(strcmp(p->_chave, chave) == 0) {
                return p;
            }
        }
        return nullptr;
    }

  private:
    friend class GerenciadorParametros;

    const char *_grupo;
    const char *_nome;
    const char *_chave;
    int _padrao;
    int _minimo;
    int _maximo;
    int _valor;
    int _valorSalvo;
    Parametro *_proximo = nullptr;

    // Inicializado com zero antes de qualquer construtor rodar, então a
    // ordem em que os parâmetros de arquivos diferentes se registram não
    // importa.
    inline static Parametro *_primeiro = nullptr;

    static bool vemAntes(const Parametro *a, const Parametro *b) {
        const int g = strcmp(a->_grupo, b->_grupo);
        return g != 0 ? g < 0 : strcmp(a->_nome, b->_nome) < 0;
    }

    void registrar() {
        Parametro **lugar = &_primeiro;
        while(*lugar != nullptr && vemAntes(*lugar, this)) {
            lugar = &(*lugar)->_proximo;
        }
        _proximo = *lugar;
        *lugar = this;
    }
};

// Onde os valores ficam guardados. No robô é a NVS (Parametros.cpp); no
// teste do PC, uma memória falsa.
class ArmazenamentoParametros {
  public:
    virtual ~ArmazenamentoParametros() = default;
    // false = chave não existe (ou não deu para ler).
    virtual bool ler(const char *chave, int &valor) = 0;
    virtual bool gravar(const char *chave, int valor) = 0;
    virtual bool apagar(const char *chave) = 0;
};

// Carrega, salva e confere os parâmetros. Sem Arduino: os avisos saem por
// uma função que quem chama escolhe (no robô, o Serial).
class GerenciadorParametros {
  public:
    using Aviso = void (*)(const char *mensagem);

    explicit GerenciadorParametros(ArmazenamentoParametros &armazenamento, Aviso aviso = nullptr)
        : _armazenamento(armazenamento), _aviso(aviso) {}

    // Chave vazia, longa demais ou repetida no robô não vai para a NVS (o
    // parâmetro funciona com o padrão) e gera aviso no carregar().
    static bool chaveValida(const Parametro *p) {
        const size_t tamanho = strlen(p->_chave);
        if(tamanho == 0 || tamanho > Parametro::TAMANHO_MAX_CHAVE) {
            return false;
        }
        for(const Parametro *outro = Parametro::_primeiro; outro != nullptr; outro = outro->_proximo) {
            if(outro != p && strcmp(outro->_chave, p->_chave) == 0) {
                return false;
            }
        }
        return true;
    }

    // Chamar no setup(), antes de qualquer código usar os parâmetros. Desfaz
    // o que foi mudado pelo site e não foi salvo. Valor
    // salvo fora da faixa (o mínimo ou o máximo mudou no código) é trazido
    // para dentro dela, com aviso. Retorna quantos vieram da NVS.
    int carregar() {
        int carregados = 0;
        for(Parametro *p = Parametro::_primeiro; p != nullptr; p = p->_proximo) {
            if(!chaveValida(p)) {
                avisar("[PARAM] ERRO: chave '%s' (%s) vazia, longa demais (max 15) ou repetida. Usando o padrao.",
                       p->_chave, p->_nome);
                continue;
            }
            // Sem chave na NVS = padrão. Assim o carregar() sempre deixa a RAM
            // igual à NVS, mesmo chamado de novo depois de mudanças pelo site.
            int salvo = 0;
            if(!_armazenamento.ler(p->_chave, salvo)) {
                p->_valor = p->_padrao;
                p->_valorSalvo = p->_padrao;
                continue;
            }
            int valor = salvo;
            if(valor < p->_minimo) {
                valor = p->_minimo;
            }
            if(valor > p->_maximo) {
                valor = p->_maximo;
            }
            if(valor != salvo) {
                avisar("[PARAM] AVISO: '%s' salvo como %d, fora de %d..%d. Usando %d.", p->_nome, salvo, p->_minimo,
                       p->_maximo, valor);
            }
            p->_valor = valor;
            p->_valorSalvo = valor;
            carregados++;
        }
        return carregados;
    }

    // Grava o que está diferente do padrão e apaga o que voltou a ele.
    // Retorna false se alguma gravação falhou.
    bool salvar() {
        bool ok = true;
        for(Parametro *p = Parametro::_primeiro; p != nullptr; p = p->_proximo) {
            if(!chaveValida(p) || p->_valor == p->_valorSalvo) {
                continue;
            }
            const bool gravou = p->_valor == p->_padrao ? _armazenamento.apagar(p->_chave)
                                                        : _armazenamento.gravar(p->_chave, p->_valor);
            if(gravou) {
                p->_valorSalvo = p->_valor;
            }
            else {
                avisar("[PARAM] ERRO: nao deu para salvar '%s'.", p->_nome);
                ok = false;
            }
        }
        return ok;
    }

  private:
    ArmazenamentoParametros &_armazenamento;
    Aviso _aviso;

    template <class... Args> void avisar(const char *formato, Args... args) {
        if(_aviso == nullptr) {
            return;
        }
        char texto[160];
        snprintf(texto, sizeof(texto), formato, args...);
        _aviso(texto);
    }
};

// Lista de parâmetros que o site lê, em JSON compacto:
//   [{"k":"vel_giro","g":"Busca","n":"Giro da busca (%)","v":65,"s":65,"d":65,"min":0,"max":100},...]
// v = valor em uso, s = salvo na NVS, d = padrão do código. Os textos vão
// como estão: não use aspas nem barra invertida em grupo, nome ou chave.
template <class Texto> void montarParametrosJson(Texto &out) {
    out += "[";
    bool primeiro = true;
    for(const Parametro *p = Parametro::primeiro(); p != nullptr; p = p->proximo()) {
        char numeros[96];
        snprintf(numeros, sizeof(numeros), "\",\"v\":%d,\"s\":%d,\"d\":%d,\"min\":%d,\"max\":%d}", p->valor(),
                 p->valorSalvo(), p->padrao(), p->minimo(), p->maximo());
        out += primeiro ? "{\"k\":\"" : ",{\"k\":\"";
        out += p->chave();
        out += "\",\"g\":\"";
        out += p->grupo();
        out += "\",\"n\":\"";
        out += p->nome();
        out += numeros;
        primeiro = false;
    }
    out += "]";
}
