# The Bible for Mega Drive / Genesis

*[Português](#português)*

The whole Bible on a Sega Mega Drive / Genesis cartridge, in two ROMs:

| ROM | Text | Interface |
| --- | --- | --- |
| `bible-kjv.bin` | King James Version | English |
| `biblia-acf.bin` | Almeida Corrigida Fiel (ACF) | Portuguese |

| Start | Chapters, with a picture for each book |
| --- | --- |
| <img src="docs/v2/en-home.png" alt="Start" width="400"> | <img src="docs/v2/en-chapters.png" alt="Chapters, with a picture for each book" width="400"> |

| Reading | Search, with word suggestions |
| --- | --- |
| <img src="docs/v2/en-reading.png" alt="Reading" width="400"> | <img src="docs/v2/en-search.png" alt="Search, with word suggestions" width="400"> |

| Search results |
| --- |
| <img src="docs/v2/en-results.png" alt="Search results" width="400"> |


### Features

- All 66 books, with a full-screen picture for each one, shown darkened behind the text while you read.
- Proportional font with thick strokes, drawn for old TVs, and margins that keep everything inside the visible area.
- Search the whole Bible: every word you type must be in the verse, words are suggested as you type, and accents do not matter.
- Up to 40 bookmarks. They and the last place you read are kept in battery-backed memory (SRAM).
- Each ROM fits in 4 MB, with no bank switching.

### Controls

| Button | While reading |
| --- | --- |
| Up / Down | previous or next verse |
| Left / Right | page; at the end, changes chapter |
| A | marks or unmarks the verse |
| B | back |
| C | next chapter (on a 6-button pad, X and Z go to the previous and next one) |
| Start | back to the start |

The bar at the bottom of each screen says what the buttons do there.

### What was tested

Every screen of both ROMs was checked in Genesis Plus GX, including saving and loading the bookmarks. The English ROM was also started in
Mednafen. **It has not been tested on a real console yet.** To keep the bookmarks, the cartridge needs save memory.

### Build

You need [SGDK](https://github.com/Stephane-D/SGDK) 2.x with an `m68k-elf` GCC, in `~/SGDK` or in the folder given by `GDK`, and Python 3.

```bash
./build.sh
```

`./build.sh en` or `./build.sh pt` builds only one ROM. `./build.sh pics` also converts the pictures in `art/` again (needs Pillow, NumPy
and Java).

`python3 tools/check_text.py` reads the packed text and the search index back and compares all of it with the source.
`tools/emu_test.py` presses buttons in a libretro core and saves screenshots.

### Folders

- `src/`, `inc/`: the program, in C
- `art/`: the pictures; `res/pics/`: the same ones converted to tiles
- `tools/`: text, font and picture converters, and the tests
- `king_james_bible.txt`, `acf_clean.json`: the texts

### Version 1

<img src="docs/v1/screenshot-02.png" alt="Version 1, books" width="260"> <img src="docs/v1/screenshot-04.png" alt="Version 1, reading" width="260">

The first version had a 4.85 MB ROM, more than the console can address without extra hardware. It is still in the Git history.

No license file is included.

© Eliel 2026

---

## Português

A Bíblia inteira num cartucho de Mega Drive, em duas ROMs:

| ROM | Texto | Interface |
| --- | --- | --- |
| `biblia-acf.bin` | Almeida Corrigida Fiel (ACF) | português |
| `bible-kjv.bin` | King James Version | inglês |

| Início | Livros |
| --- | --- |
| <img src="docs/v2/pt-home.png" alt="Início" width="400"> | <img src="docs/v2/pt-books.png" alt="Livros" width="400"> |

| Capítulos, com uma imagem para cada livro | Leitura, com versículo marcado |
| --- | --- |
| <img src="docs/v2/pt-chapters.png" alt="Capítulos, com uma imagem para cada livro" width="400"> | <img src="docs/v2/pt-reading.png" alt="Leitura, com versículo marcado" width="400"> |

| Resultado da pesquisa | Sobre e controles |
| --- | --- |
| <img src="docs/v2/pt-results.png" alt="Resultado da pesquisa" width="400"> | <img src="docs/v2/pt-about.png" alt="Sobre e controles" width="400"> |


### O que tem

- Os 66 livros, cada um com uma imagem de tela cheia, que fica escurecida atrás do texto durante a leitura.
- Letra proporcional de traço grosso, desenhada para TV de tubo, e margens que mantêm tudo dentro da área visível.
- Pesquisa na Bíblia inteira: todas as palavras digitadas precisam estar no versículo, há sugestões enquanto você digita e os acentos não
  fazem diferença.
- Até 40 marcadores. Eles e o último ponto de leitura ficam guardados na memória com bateria (SRAM).
- Cada ROM cabe em 4 MB, sem troca de bancos.

### Controles

| Botão | Na leitura |
| --- | --- |
| Cima / Baixo | versículo anterior ou seguinte |
| Esquerda / Direita | página; no fim, muda de capítulo |
| A | marca ou desmarca o versículo |
| B | voltar |
| C | próximo capítulo (no controle de 6 botões, X e Z vão ao anterior e ao próximo) |
| Start | volta ao início |

A barra embaixo de cada tela diz o que os botões fazem ali.

### O que foi testado

Todas as telas das duas ROMs foram conferidas no Genesis Plus GX, incluindo gravar e ler os marcadores. A ROM em inglês também foi aberta no
Mednafen. **Ainda não foi testada num console de verdade.** Para guardar os marcadores, o cartucho precisa ter memória de gravação.

### Compilar

É preciso o [SGDK](https://github.com/Stephane-D/SGDK) 2.x com um GCC `m68k-elf`, em `~/SGDK` ou na pasta indicada por `GDK`, e Python 3.

```bash
./build.sh
```

`./build.sh en` ou `./build.sh pt` gera só uma das ROMs. `./build.sh pics` também converte de novo as imagens de `art/` (precisa de Pillow,
NumPy e Java).

### Versão 1

A primeira versão tinha uma ROM de 4,85 MB, mais do que o console consegue acessar sem hardware extra. Ela continua no histórico do Git.

Ainda não há arquivo de licença.

© Eliel 2026
