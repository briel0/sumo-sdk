#pragma once
#include "RobotTypes.hpp"
#include <stddef.h>
#include <stdio.h>

// Monta o perfil que o site lê ao conectar, a partir das tabelas do robô:
//   {"robot_name":"Arruela","macros":["FRENTÃO",...],"searches":[[1,"BUSCA PADRÃO"],...],"has_weapons":false}
// Em "macros" o id é a posição na lista, a mesma do ABERTURAS. Os nomes vão
// como estão: não use aspas nem barra invertida neles.
// Texto é qualquer string com += de const char* (String do Arduino, ou
// std::string no teste do PC). Opcao é OpcaoBusca ou OpcaoBuscaFn: daqui só
// saem o id e o nome.
template <class Texto, class Opcao>
void montarPerfilJson(Texto &out, const char *nomeRobo, const Abertura *aberturas, size_t numAberturas,
                      const Opcao *buscas, size_t numBuscas, bool temArma, const char *const *testes = nullptr,
                      size_t numTestes = 0, bool temRota = false) {
    out += "{\"robot_name\":\"";
    out += nomeRobo;
    out += "\",\"macros\":[";
    for(size_t i = 0; i < numAberturas; i++) {
        out += i > 0 ? ",\"" : "\"";
        out += aberturas[i].nome;
        out += "\"";
    }
    out += "],\"searches\":[";
    for(size_t i = 0; i < numBuscas; i++) {
        char id[16];
        snprintf(id, sizeof(id), "%s[%d,\"", i > 0 ? "," : "", buscas[i].id);
        out += id;
        out += buscas[i].nome;
        out += "\"]";
    }
    out += "],\"tests\":[";
    for(size_t i = 0; i < numTestes; i++) {
        out += i > 0 ? ",\"" : "\"";
        out += testes[i];
        out += "\"";
    }
    out += "],\"has_weapons\":";
    out += temArma ? "true" : "false";
    out += temRota ? ",\"has_route\":true}" : "}";
}
