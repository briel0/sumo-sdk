#include "ParametrosNvs.hpp"
#include <Arduino.h>
#include <Preferences.h>

namespace {

    constexpr char NVS_NAMESPACE[] = "parametros";

    // Abre e fecha a NVS a cada operação: a gravação vem da task do Bluedroid
    // (site) e a leitura, do setup(), e não fica nada aberto entre elas.
    class ArmazenamentoNvs : public ArmazenamentoParametros {
      public:
        bool ler(const char *chave, int &valor) override {
            Preferences prefs;
            if(!prefs.begin(NVS_NAMESPACE, true)) {
                return false; // namespace ainda não existe: nada salvo
            }
            const bool existe = prefs.isKey(chave);
            if(existe) {
                valor = prefs.getInt(chave, 0);
            }
            prefs.end();
            return existe;
        }

        bool gravar(const char *chave, int valor) override {
            Preferences prefs;
            if(!prefs.begin(NVS_NAMESPACE, false)) {
                return false;
            }
            const bool ok = prefs.putInt(chave, valor) == sizeof(int32_t);
            prefs.end();
            return ok;
        }

        bool apagar(const char *chave) override {
            Preferences prefs;
            if(!prefs.begin(NVS_NAMESPACE, false)) {
                return false;
            }
            // Chave que não existe já está "apagada".
            const bool ok = !prefs.isKey(chave) || prefs.remove(chave);
            prefs.end();
            return ok;
        }
    };

    void avisarNoSerial(const char *mensagem) {
        Serial.println(mensagem);
    }

    ArmazenamentoNvs armazenamento;
    GerenciadorParametros gerenciador(armazenamento, avisarNoSerial);

}

namespace ParametrosNvs {

    void carregar() {
        const int carregados = gerenciador.carregar();
        Serial.printf("[PARAM] %d parametro(s) com valor salvo no robo, o resto no padrao do codigo.\n", carregados);
    }

    bool salvar() {
        const bool ok = gerenciador.salvar();
        Serial.println(ok ? "[PARAM] Parametros salvos." : "[PARAM] ERRO ao salvar parametros.");
        return ok;
    }

}
