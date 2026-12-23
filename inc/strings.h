/* Every text of the interface. The compiler turns UTF-8 into Latin-1 (-fexec-charset). \001 and \002 are arrows. */
#ifndef STRINGS_H
#define STRINGS_H
#ifdef LANG_PT
#define BOOK_NAMES { \
    "Gênesis", "Êxodo", "Levítico", "Números", "Deuteronômio", "Josué", \
    "Juízes", "Rute", "1 Samuel", "2 Samuel", "1 Reis", "2 Reis", \
    "1 Crônicas", "2 Crônicas", "Esdras", "Neemias", "Ester", "Jó", \
    "Salmos", "Provérbios", "Eclesiastes", "Cânticos", "Isaías", "Jeremias", \
    "Lamentações", "Ezequiel", "Daniel", "Oséias", "Joel", "Amós", \
    "Obadias", "Jonas", "Miquéias", "Naum", "Habacuque", "Sofonias", \
    "Ageu", "Zacarias", "Malaquias", "Mateus", "Marcos", "Lucas", \
    "João", "Atos", "Romanos", "1 Coríntios", "2 Coríntios", "Gálatas", \
    "Efésios", "Filipenses", "Colossenses", "1 Tessalonicenses", "2 Tessalonicenses", "1 Timóteo", \
    "2 Timóteo", "Tito", "Filemom", "Hebreus", "Tiago", "1 Pedro", \
    "2 Pedro", "1 João", "2 João", "3 João", "Judas", "Apocalipse" }
#define S_OLD        "Antigo Testamento"
#define S_NEW        "Novo Testamento"
#define S_CONTINUE   "Continuar: "
#define S_BOOKS      "Livros"
#define S_SEARCH     "Pesquisar"
#define S_MARKS      "Marcadores"
#define S_ABOUT      "Sobre e controles"
#define S_ABOUT_T    "Sobre"
#define S_CHAPTER    " capítulo"
#define S_CHAPTERS   " capítulos"
#define S_VERSE      "versículo "
#define S_WORDS      "palavras do texto"
#define S_HINT1      "Complete ou escolha na lista."
#define S_HINT2      "Acentos não fazem diferença."
#define S_NOTHING    "Nenhum versículo tem essas palavras."
#define S_NOTHING2   "Aperte B para mudar a pesquisa."
#define S_NOMARKS    "Ainda não há marcadores."
#define S_NOMARKS2   "Na leitura, A marca o versículo."
#define S_FULL       "Os 40 marcadores estão em uso"
#define S_OF         " de "
#define F_BOOKS      "{A} abrir|{B} voltar|{\001 \002} página"
#define F_CHAPTERS   "{A} ler|{B} livros"
#define F_READ       "{A} marcar|{B} voltar|{\001\002} página|{C} próx. cap."
#define F_SEARCH     "{A} letra|{B} apaga|{C} espaço|{START} busca"
#define F_RESULTS    "{A} ler|{B} voltar|{\001 \002} página"
#define F_MARKS      "{A} ler|{B} voltar|{C} remover"
#define F_NOMARKS    "{B} voltar"
#define A_1          "Bíblia Sagrada para Mega Drive"
#define A_2          "Almeida Corrigida Fiel (ACF)"
#define A_3          "\251 Eliel 2026"
#define A_4          "Na leitura:"
#define A_K1         "versículo anterior ou seguinte"
#define A_K2         "página; no fim, muda de capítulo"
#define A_K3         "marca ou desmarca o versículo"
#define A_K4         "próximo capítulo (6 botões: X, Z)"
#define A_K5         "volta ao início"
#else
#define BOOK_NAMES { \
    "Genesis", "Exodus", "Leviticus", "Numbers", "Deuteronomy", "Joshua", \
    "Judges", "Ruth", "1 Samuel", "2 Samuel", "1 Kings", "2 Kings", \
    "1 Chronicles", "2 Chronicles", "Ezra", "Nehemiah", "Esther", "Job", \
    "Psalms", "Proverbs", "Ecclesiastes", "Song of Solomon", "Isaiah", "Jeremiah", \
    "Lamentations", "Ezekiel", "Daniel", "Hosea", "Joel", "Amos", \
    "Obadiah", "Jonah", "Micah", "Nahum", "Habakkuk", "Zephaniah", \
    "Haggai", "Zechariah", "Malachi", "Matthew", "Mark", "Luke", \
    "John", "Acts", "Romans", "1 Corinthians", "2 Corinthians", "Galatians", \
    "Ephesians", "Philippians", "Colossians", "1 Thessalonians", "2 Thessalonians", "1 Timothy", \
    "2 Timothy", "Titus", "Philemon", "Hebrews", "James", "1 Peter", \
    "2 Peter", "1 John", "2 John", "3 John", "Jude", "Revelation" }
#define S_OLD        "Old Testament"
#define S_NEW        "New Testament"
#define S_CONTINUE   "Continue: "
#define S_BOOKS      "Books"
#define S_SEARCH     "Search"
#define S_MARKS      "Bookmarks"
#define S_ABOUT      "About and controls"
#define S_ABOUT_T    "About"
#define S_CHAPTER    " chapter"
#define S_CHAPTERS   " chapters"
#define S_VERSE      "verse "
#define S_WORDS      "words in the text"
#define S_HINT1      "Finish the word or pick it on the list."
#define S_HINT2      "Every word you type must be in the verse."
#define S_NOTHING    "No verse has all these words."
#define S_NOTHING2   "Press B to change the search."
#define S_NOMARKS    "No bookmarks yet."
#define S_NOMARKS2   "While reading, A marks the verse."
#define S_FULL       "All 40 bookmarks are in use"
#define S_OF         " of "
#define F_BOOKS      "{A} open|{B} back|{\001 \002} page"
#define F_CHAPTERS   "{A} read|{B} books"
#define F_READ       "{A} mark|{B} back|{\001\002} page|{C} next chapter"
#define F_SEARCH     "{A} letter|{B} erase|{C} space|{START} search"
#define F_RESULTS    "{A} read|{B} back|{\001 \002} page"
#define F_MARKS      "{A} read|{B} back|{C} remove"
#define F_NOMARKS    "{B} back"
#define A_1          "The Bible for Sega Mega Drive / Genesis"
#define A_2          "King James Version (Project Gutenberg)"
#define A_3          "\251 Eliel 2026"
#define A_4          "While reading:"
#define A_K1         "previous or next verse"
#define A_K2         "page; at the end, changes chapter"
#define A_K3         "marks or unmarks the verse"
#define A_K4         "next chapter (6 buttons: X, Z)"
#define A_K5         "back to the start"
#endif
#endif
