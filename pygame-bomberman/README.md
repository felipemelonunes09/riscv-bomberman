# RiscPlay Bomberman — Pygame

Versão desktop em Pygame do Bomberman presente em `riscplay-studio`. Ela usa os
mesmos sprites da pasta `assets`, mas possui execução independente do emulador
RISC-V.

## Executar

Requer Python 3.10 ou superior.

```sh
cd pygame-bomberman
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install -r requirements.txt
python3 main.py
```

No Windows, ative o ambiente com `.venv\Scripts\activate` e use `python` no
lugar de `python3`.

## Controles

- Setas ou WASD: movimentação.
- Espaço ou Z: colocar bomba.
- Enter, Espaço ou Z: iniciar e avançar pelas telas.
- Escape: sair.

## Regras incluídas

- Dois estágios, mapa maior que a tela e câmera por blocos.
- Paredes fixas, tijolos destrutíveis e saída escondida.
- Limite de duas bombas para o jogador.
- Inimigos animados que perseguem o jogador, destroem obstáculos e usam bombas.
- IA que procura uma rota de fuga antes de plantar e evita bombas e explosões.
- Segundo estágio mais rápido e vitória após eliminar os inimigos e alcançar a
  saída.

Os sons específicos do hardware RiscPlay não foram reproduzidos nesta versão,
pois o projeto original gera o áudio diretamente pela APU em código C.
