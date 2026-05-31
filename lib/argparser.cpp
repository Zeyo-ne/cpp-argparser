#include "argparser.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>

namespace nargparse {

static char* StrDup(const char* s) { // статик значит, что мы не сможем обратьстья к функции вне файла этого6 используется для вспомогательных фукнций
  if (!s) return nullptr; //у нулл - 0х0 макрос, а налптр - именно ничего
  std::size_t n = std::strlen(s); // сайзт равен беззнаковому лонгу(только в +) для хранения длинны массива/строки и т д
  char* p = static_cast<char*>(std::malloc(n + 1)); // маллок для выделения памяти, +1 потому что расширяем, возвращает войд поинтер(указатель), но с помощью static_cast<char*> приравнивается к строке
  if (!p) return nullptr; // для случая когда закончилась оперативка
  std::memcpy(p, s, n + 1); // в строку п копируем строку с, но размером на 1 больше. меммув - безопасно копирует(за счет отдельного буфера, проверяет, что изначально память, которую я копировал, можно записать), мемсет - массив заполняется одинаковым чем-то, мемкопи - копирование
  return p; 
} // расширяет мою функцию

static bool IsEqual(const char* a, const char* b) {
  if (!a || !b) return false;
  return std::strcmp(a, b) == 0;
}

static bool IsEmptyStr(const char* s) { return !s || *s == '\0'; } // \0 - как с++ заканчивает строку

typedef void (*ElemCopyFn)(void* dst, const void* src); // войд* - для того чтобы подсатвить любой удобный тип данных
typedef void (*ElemFreeFn)(void* elem);

struct Vec {
  char* data; // строка данных, поданных в программу, поинтер - хранение адреса памяти
  int size; // кол-во эл-ов
  int cap; // максимально возможное кол-во
  int elem_size; // каждый тип данных занимает разное кол-во байт данных, т е начальнное го значение задает тип данных
  ElemCopyFn copy_fn;  // копирование элементов
  ElemFreeFn free_fn;  // очистка после окончания программы конкретного элемента
};

static void VecInit(Vec* v, int elem_size, ElemCopyFn copy_fn,
                    ElemFreeFn free_fn) { // в начале выполнения программы задаю начальные значения(инициализация)
  v->data = nullptr; // -> значит третий уровень после фамилии и имени(рост вес)
  v->size = 0; // -> пишется из-за того, что мы ссылаемся на указатель, а не по ссылке(разименовывем вектор и обрщаемся к данным конкретным - (*v).данные)
  v->cap = 0;
  v->elem_size = elem_size;
  v->copy_fn = copy_fn;
  v->free_fn = free_fn;
}

static bool VecEnsureCap(Vec* v, int need_one_more) { // сначала выделяется память под пустое, но уже увеличенное, а после копируется старое в него
  if (v->size + need_one_more <= v->cap) return true; // проверка на надобность расширения
  int new_cap = v->cap == 0 ? 4 : v->cap * 2; // тернарный оператор 
  while (new_cap < v->size + need_one_more) new_cap *= 2; // расширенние до надобного размера
  char* nd = static_cast<char*>( 
      std::realloc(v->data, new_cap * v->elem_size)); // в отличии от маллока в реаллоке будет уже что-то записано, довыделение памяти
  if (!nd) return false; // не удалось расширить буфер
  v->data = nd;
  v->cap = new_cap;
  return true;
}

static bool VecPush(Vec* v, const void* src) { // массив, который может расширяться, аналог списка в питоне, абстрактная динамическая структура данных(сама функция как аппенд)
  if (!VecEnsureCap(v, 1)) return false; // не удалось выделить место под новый элемент
  void* dst = v->data + v->size * v->elem_size; // ставим указатель на пустое место, которое мы создали в эншуре
  if (v->copy_fn) { // если существует функция копирования, то вызываем функцию
    v->copy_fn(dst, src); // бывает только с чаром - строкой
  } else {
    std::memcpy(dst, src, v->elem_size); // также как и было до этого
  }
  ++v->size; // увеличиваем кол-во элементов
  return true;
}

static void VecFree(Vec* v) { // в конце выполнения очистка памяти, выделенной для вектора
  if (v->free_fn && v->data) { // опять же только для строк 
    for (int i = 0; i < v->size; ++i) { // проходимся по элементами и удаляем их
      void* elem = v->data + i * v->elem_size; 
      v->free_fn(elem);
    }
  }
  std::free(v->data); // освобождения памяти, которая выделена под вектор
  v->data = nullptr; // можно удалить, но для полноты инициализации она осталась
  v->size = 0; // инит
  v->cap = 0;// инит
  v->elem_size = 0;// инит
  v->copy_fn = nullptr; // зануление
  v->free_fn = nullptr; // задаем значении
}

static void CopyStringPtrDup(void* dst, const void* src) {
  const char* s = *(const char* const*)src; // присовение типа данных строчка
  char* dup = StrDup(s ? s : ""); // обращение к функции расширения
  *(char**)dst = dup; // звездочка значит, что в первый из подмасивов я ставлю созданный дупликат, а две звезды - массив массивов
}

static void FreeStringElem(void* elem) { 
  char* s = *(char**)elem; // элемент из даты передаю в строчку
  std::free(s); // очищаю ее и т о очищается элемент, т к с - это указатель на память элемента
}

enum ArgKind { kKindFlag = 0, kKindInt = 1, kKindFloat = 2, kKindString = 3 }; // перечисление способов обращения к типу данных, для человек - читабельность, а для компилятора - автозамена переменной

struct Option {
  ArgKind kind;
  bool is_named;

  char* short_name;
  char* long_name;

  char* title;       
  char* description; 

  int nargs;
  bool seen_single;

  void* storage;    // хранимые команды        
  std::size_t str_capacity;  

  IntValidator int_validator;
  FloatValidator float_validator;
  StringValidator str_validator; // про доп функции к типам данных
  char* validation_message;

  Vec rep; 

  int consumed; // сколько позиционных аргументов в команда
};

struct ParserImpl {
  char* program; // название
  std::size_t max_string_len; // длина термилаьной строки

  Option* opts; // именованные(название функции)
  int opt_count;
  int opt_cap;

  Option** positionals; // позиционные(какие переменные в функции)
  int pos_count;
  int pos_cap;

  bool has_help; // нужна ли помощь
  bool help_value; // какая именно помощь
};

typedef ParserImpl* ParserPtr; // более удобно переименовываем


static void ParserEnsureOptCap(ParserPtr p) { // тоже самое, что и для вектора, но теперь структура данных опшнс
  if (p->opt_count == p->opt_cap) {
    int new_cap = p->opt_cap == 0 ? 8 : p->opt_cap * 2;
    Option* no = static_cast<Option*>(
        std::realloc(p->opts, new_cap * sizeof(Option))); // сайзоф - сколько байт занимает стркуктура в памяти
    if (!no) return; // аналлогично векторам не хватило оперативки
    p->opts = no; // переприсавиваем значения
    p->opt_cap = new_cap; // переприсавиваем значения
  }
}

static void ParserPosPush(ParserPtr p, Option* o) { // аналогично пушу для векотров
  if (p->pos_count == p->pos_cap) {
    int new_cap = p->pos_cap == 0 ? 4 : p->pos_cap * 2;
    Option** np = static_cast<Option**>(
        std::realloc(p->positionals, new_cap * sizeof(Option*)));
    if (!np) return;
    p->positionals = np;
    p->pos_cap = new_cap;
  }
  p->positionals[p->pos_count++] = o;
}

static Option* FindByShort(ParserPtr p, const char* s) { // поиск по коротокому способу обращения
  for (int i = 0; i < p->opt_count; ++i) {
    Option* o = &p->opts[i];
    if (o->is_named && o->short_name && IsEqual(o->short_name, s)) {
      return o;
    }
  }
  return nullptr;
}

static Option* FindByLong(ParserPtr p, const char* s) { // поиск по длинному способу обращения
  for (int i = 0; i < p->opt_count; ++i) {
    Option* o = &p->opts[i];
    if (o->is_named && o->long_name && IsEqual(o->long_name, s)) {
      return o;
    }
  }
  return nullptr;
}

static Option* FindByTitle(ParserPtr p, const char* t) { // // поиск по заголовку(пользователь сам может что-то задать)
  if (!t) return nullptr;
  for (int i = 0; i < p->opt_count; ++i) {
    Option* o = &p->opts[i];
    if (o->title && std::strcmp(o->title, t) == 0) return o;
  }
  return nullptr;
}


ArgumentParser CreateParser(const char* program_name) {
  return CreateParser(program_name, 128); // максленарг из тестов
}

ArgumentParser CreateParser(const char* program_name,
                            std::size_t max_string_len) { // перегрузка вместо задания значения по умолчанию
  ParserPtr p = static_cast<ParserPtr>(std::calloc(1, sizeof(ParserImpl))); // статическая память в массиве(нерасширяемая) переходит в динамическую
  if (!p) return nullptr;
  p->program = StrDup(program_name ? program_name : "program");
  p->max_string_len = max_string_len;
  p->opts = nullptr;
  p->opt_count = 0;
  p->opt_cap = 0;
  p->positionals = nullptr;
  p->pos_count = 0;
  p->pos_cap = 0;
  p->has_help = false;
  p->help_value = false;
  return p;
}

static void InitCommon(Option* o, ArgKind kind, const char* short_name,
                       const char* long_name, const char* title,
                       const char* description, int nargs, bool is_named) { // инициализация аргумента
  std::memset(o, 0, sizeof(Option)); // мемсет - массив заполняется одинаковым чем-то,
  o->kind = kind;
  o->is_named = is_named;
  o->short_name = StrDup(short_name);
  o->long_name = StrDup(long_name);
  o->title = StrDup(title ? title : "");
  o->description = StrDup(description ? description : "");
  o->nargs = nargs;
  o->seen_single = false;
  o->storage = nullptr;
  o->str_capacity = 0;
  o->int_validator = nullptr;
  o->float_validator = nullptr;
  o->str_validator = nullptr;
  o->validation_message = nullptr;
  if (kind == kKindInt) {
    VecInit(&o->rep, sizeof(int), nullptr, nullptr);
  } else if (kind == kKindFloat) {
    VecInit(&o->rep, sizeof(float), nullptr, nullptr);
  } else if (kind == kKindString) {
    VecInit(&o->rep, sizeof(char*), CopyStringPtrDup, FreeStringElem);
  } else {
    VecInit(&o->rep, 1, nullptr, nullptr);
  }
  o->consumed = 0;
}

void FreeParser(ArgumentParser parser) { // освобождение памяти, выделенной для парсера
  if (!parser) return;
  ParserPtr p = parser;
  for (int i = 0; i < p->opt_count; ++i) { // здесь для опшна
    Option* o = &p->opts[i];
    std::free(o->short_name);
    std::free(o->long_name);
    std::free(o->title);
    std::free(o->description);
    std::free(o->validation_message);
    VecFree(&o->rep);
  }
  std::free(p->opts);
  std::free(p->positionals);
  std::free(p->program);
  std::free(p);
}


void AddFlag(ArgumentParser parser, const char* short_name,
             const char* long_name, bool* storage, const char* description) {
  AddFlag(parser, short_name, long_name, storage, description, false);
} // перегружаем значение есть ли что выполнять

void AddFlag(ArgumentParser parser, const char* short_name,
             const char* long_name, bool* storage, const char* description,
             bool default_value) { // добавление флага(будет ли что-то выполняться)
  if (!parser) return;
  ParserPtr p = parser;
  ParserEnsureOptCap(p);
  Option* o = &p->opts[p->opt_count++];

  const char* title = long_name ? long_name : (short_name ? short_name : "");
  InitCommon(o, kKindFlag, short_name, long_name, title, description,
             kNargsOptional, true);
  o->storage = storage;
  if (o->storage) *static_cast<bool*>(o->storage) = default_value; 
} // перегрузка

static void AddPosInt(ParserPtr p, int* storage, const char* name, int nargs,
                      IntValidator validator, const char* msg) { // добавление позиционного аргумента, если он инт
  ParserEnsureOptCap(p);
  Option* o = &p->opts[p->opt_count++];
  InitCommon(o, kKindInt, nullptr, nullptr, name, name, nargs, false);
  o->storage = storage;
  o->int_validator = validator;
  o->validation_message = StrDup(msg);
  ParserPosPush(p, o);
}

void AddArgument(ArgumentParser parser, int* storage, const char* name) {
  AddArgument(parser, storage, name, kNargsRequired, nullptr, nullptr);
} // перегружаем валидаторы для инта тайтл

void AddArgument(ArgumentParser parser, int* storage, const char* name,
                 int nargs, IntValidator validator,
                 const char* validation_message) {
  if (!parser) return;
  ParserPtr p = parser;
  AddPosInt(p, storage, name, nargs, validator, validation_message);
} // перегрузка

void AddArgument(ArgumentParser parser, const char* short_name,
                 const char* long_name, int* storage, const char* description,
                 int nargs, IntValidator validator,
                 const char* validation_message) { // перегружаем валидаторы для инта с шорт и лонг обращениями
  if (!parser) return;
  ParserPtr p = parser;
  ParserEnsureOptCap(p);
  Option* o = &p->opts[p->opt_count++];
  InitCommon(o, kKindInt, short_name, long_name, description, description,
             nargs, true);
  o->storage = storage;
  o->int_validator = validator;
  o->validation_message = StrDup(validation_message);
}  // перегрузка

static void AddPosFloat(ParserPtr p, float* storage, const char* name,
                        int nargs, FloatValidator validator, const char* msg) { // аналогично для флоата, а не инта
  ParserEnsureOptCap(p);
  Option* o = &p->opts[p->opt_count++];
  InitCommon(o, kKindFloat, nullptr, nullptr, name, name, nargs, false);
  o->storage = storage;
  o->float_validator = validator;
  o->validation_message = StrDup(msg);
  ParserPosPush(p, o);
}

void AddArgument(ArgumentParser parser, float* storage, const char* name) {
  AddArgument(parser, storage, name, kNargsRequired, nullptr, nullptr);
}

void AddArgument(ArgumentParser parser, float* storage, const char* name,
                 int nargs, FloatValidator validator,
                 const char* validation_message) {
  if (!parser) return;
  ParserPtr p = parser;
  AddPosFloat(p, storage, name, nargs, validator, validation_message);
}

void AddArgument(ArgumentParser parser, const char* short_name,
                 const char* long_name, float* storage,
                 const char* description, int nargs,
                 FloatValidator validator,
                 const char* validation_message) {
  if (!parser) return;
  ParserPtr p = parser;
  ParserEnsureOptCap(p);
  Option* o = &p->opts[p->opt_count++];
  InitCommon(o, kKindFloat, short_name, long_name, description, description,
             nargs, true);
  o->storage = storage;
  o->float_validator = validator;
  o->validation_message = StrDup(validation_message);
}

static void AddPosStr(ParserPtr p, char* storage, const char* name, int nargs,
                      StringValidator validator, const char* msg) { // аналогично для чара строчка
  ParserEnsureOptCap(p);
  Option* o = &p->opts[p->opt_count++];
  InitCommon(o, kKindString, nullptr, nullptr, name, name, nargs, false);
  o->storage = storage;
  o->str_capacity = p->max_string_len;
  o->str_validator = validator;
  o->validation_message = StrDup(msg);
  ParserPosPush(p, o);
}

static void AddNamedStr(ParserPtr p, const char* short_name,
                        const char* long_name, char* storage,
                        const char* description, int nargs,
                        StringValidator validator, const char* msg) {
  ParserEnsureOptCap(p);
  Option* o = &p->opts[p->opt_count++];
  InitCommon(o, kKindString, short_name, long_name, description, description,
             nargs, true);
  o->storage = storage;
  o->str_capacity = p->max_string_len;
  o->str_validator = validator;
  o->validation_message = StrDup(msg);
}

void AddArgument(ArgumentParser parser, void* storage, const char* name,
                 int nargs, StringValidator validator,
                 const char* validation_message) {
  if (!parser) return;
  ParserPtr p = parser;
  AddPosStr(p, static_cast<char*>(storage), name, nargs, validator,
            validation_message);
} // для строки компилятор видит char* [N] как указатель на массив размером N, мы же переделываем для строки

void AddArgument(ArgumentParser parser, const char* short_name,
                 const char* long_name, void* storage,
                 const char* description, int nargs,
                 StringValidator validator,
                 const char* validation_message) {
  if (!parser) return;
  ParserPtr p = parser;
  AddNamedStr(p, short_name, long_name, static_cast<char*>(storage),
              description, nargs, validator, validation_message);
} // уже не тайтл, а с длинным и коротким названием фуНКЦИИ

void AddHelp(ArgumentParser parser) {
  if (!parser) return;
  ParserPtr p = parser;
  if (p->has_help) return;
  p->has_help = true;
  AddFlag(p, "-h", "--help", &p->help_value, "Show help"); // в случае, если нет помощи, задаем ее флагом
} 

static bool ParseIntValue(const char* s, int* out) { // изначально позиционные аргументы являются строкой, нам нужно конвертировать и обработать их как инт или
  if (!s) return false;
  char* end = nullptr;
  long v = std::strtol(s, &end, 10); // конвертация в лонг, т к не выходит ли значение за рпеделы допустимого значения инта 
  if (s[0] == '\0' || end == s || *end != '\0') return false; // проверка на ошибки
  *out = static_cast<int>(v);  // полученный инт из лонга кастом
  return true;
}

static bool ParseFloatValue(const char* s, float* out) { // как флоат
  if (!s) return false;
  char* end = nullptr;
  float v = std::strtof(s, &end); // конвертация в флоат
  if (s[0] == '\0' || end == s || *end != '\0') return false; // проверка на ошибки
  *out = v; // полученный флоат
  return true;
}

static bool CheckAndCopyString(ParserPtr p, Option* o, const char* s) {
  if (!s || !o->storage) return false;
  std::size_t len = std::strlen(s);
  if (p->max_string_len > 0 && len >= p->max_string_len) return false;
  if (o->str_capacity > 0 && len >= o->str_capacity) return false;
  std::memcpy(static_cast<char*>(o->storage), s, len + 1); // +1 для '\0' - налтерминат
  return true;
} // тоже самое, но для строки

static bool AddValueToOption(ParserPtr p, Option* o, const char* s) { // добавление позиционных аргументов к именованным
  if (!o) return false;

  if (o->kind == kKindInt) {
    int v = 0;
    if (!ParseIntValue(s, &v)) return false;
    if (o->int_validator && !o->int_validator(v)) return false;
    if (o->storage && o->consumed == 0) {
      *static_cast<int*>(o->storage) = v;
    }
    if (o->nargs == kNargsZeroOrMore || o->nargs == kNargsOneOrMore) {
      if (!VecPush(&o->rep, &v)) return false;
    }
    ++o->consumed;
    return true;
  }

  if (o->kind == kKindFloat) {
    float v = 0.0f;
    if (!ParseFloatValue(s, &v)) return false;
    if (o->float_validator && !o->float_validator(v)) return false;
    if (o->storage && o->consumed == 0) {
      *static_cast<float*>(o->storage) = v;
    }
    if (o->nargs == kNargsZeroOrMore || o->nargs == kNargsOneOrMore) {
      if (!VecPush(&o->rep, &v)) return false;
    }
    ++o->consumed;
    return true;
  }

  if (o->kind == kKindString) {
    if (o->str_validator && !o->str_validator(s)) return false;

    if (o->storage && o->consumed == 0) {
      if (!CheckAndCopyString(p, o, s)) return false;
    }

    if (o->nargs == kNargsZeroOrMore || o->nargs == kNargsOneOrMore) {
      const char* ptr = s;
      if (!VecPush(&o->rep, &ptr)) return false;
    }

    ++o->consumed;
    return true;
  }

  return false;
} // для разных типов данных

static bool IsKnownOptionToken(ParserPtr p, const char* tok, Option** out_opt,
                               const char** out_value_eq) { // именнованный аргумент
  *out_opt = nullptr;
  *out_value_eq = nullptr;
  if (!tok || tok[0] != '-') return false; // проверка на пустоту или неправильное начало

  if (std::strncmp(tok, "--", 2) == 0) { // сравнение по н символам, т к -- это 2 символа ласт аргумент 2
    const char* eq = std::strchr(tok, '='); // поиск вхождения чара в строку
    if (eq) {
      char name[256];
      std::size_t n = static_cast<std::size_t>(eq - tok); // длина того, что между равно и минус
      if (n >= sizeof(name)) n = sizeof(name) - 1;
      std::memcpy(name, tok, n);
      name[n] = '\0'; // обозначение конца строчки
      Option* o = FindByLong(p, name); // нахождение команды 
      if (!o) return false;
      *out_opt = o;
      *out_value_eq = eq + 1;
      return true;
    } else { // для случая без равно
      Option* o = FindByLong(p, tok);
      if (!o) return false;
      *out_opt = o;
      return true;
    }
  }

  Option* o = FindByShort(p, tok); // оставшийся случай короткого аргумента
  if (!o) return false;
  *out_opt = o;
  return true;
}

static bool FeedPositional(ParserPtr p, const char* tok) { // в именнованный загоняем позиционный аргумент
  for (int i = 0; i < p->pos_count; ++i) { // ++ перед ставится для более быстрой работы с итераторами
    Option* o = p->positionals[i];
    if ((o->nargs == kNargsRequired || o->nargs == kNargsOneOrMore) &&
        o->consumed == 0) {
      return AddValueToOption(p, o, tok);
    }
    if (o->nargs == kNargsOptional && o->consumed == 0) {
      return AddValueToOption(p, o, tok);
    }
  }
  for (int i = 0; i < p->pos_count; ++i) {
    Option* o = p->positionals[i];
    if (o->nargs == kNargsZeroOrMore || o->nargs == kNargsOneOrMore) {
      return AddValueToOption(p, o, tok);
    }
  }
  return false;
}

bool Parse(ArgumentParser parser, int argc, const char* const* argv) {
  if (!parser) return false;
  ParserPtr p = parser;

  Option* waiting_value_for = nullptr;

  for (int i = 1; i < argc; ++i) { // прогоняем каждый аргумент из командной строки
    const char* tok = argv[i]; // берем из массива всех аргументов i-ый

    if (waiting_value_for) { // обработка позиционного аргумента
      if (!AddValueToOption(p, waiting_value_for, tok)) return false;
      waiting_value_for = nullptr;
      continue;
    }

    Option* named = nullptr;
    const char* value_after_eq = nullptr;
    bool looks_named = IsKnownOptionToken(p, tok, &named, &value_after_eq);

    if (looks_named && named) {
      if (named->kind == kKindFlag) {
        if (named->storage) *static_cast<bool*>(named->storage) = true;
        continue;
      }

      if ((named->nargs == kNargsRequired || named->nargs == kNargsOptional) &&
          named->seen_single) {
        return false;  
      }

      if (value_after_eq) {
        if (!AddValueToOption(p, named, value_after_eq)) return false;
        if (named->nargs == kNargsRequired || named->nargs == kNargsOptional) {
          named->seen_single = true;
        }
      } else { // для того, чтобы перейти из именнованного к позиционному
        waiting_value_for = named;
        if (named->nargs == kNargsRequired || named->nargs == kNargsOptional) {
          named->seen_single = true;
        }
      }
      continue;
    }

    if (!FeedPositional(p, tok)) return false;
  }

  if (waiting_value_for) return false;

  for (int i = 0; i < p->opt_count; ++i) { // прогонка по аргументам сначала по именнованным, потом спуск до позиционных
    Option* o = &p->opts[i]; 
    if (!o->is_named) continue;
    if (o->nargs == kNargsRequired && o->consumed == 0) return false;
    if (o->nargs == kNargsOneOrMore) {
      if (o->rep.size <= 0) return false;
    }
  }
  for (int i = 0; i < p->pos_count; ++i) {
    Option* o = p->positionals[i];
    if (o->nargs == kNargsRequired && o->consumed != 1) return false;
    if (o->nargs == kNargsOneOrMore && o->consumed <= 0) return false;
  }

  return true;
}

int GetRepeatedCount(ArgumentParser parser, const char* name) {
  if (!parser || !name) return 0;
  ParserPtr p = parser;
  Option* o = FindByTitle(p, name);
  if (!o) return 0;
  return o->rep.size;
}

bool GetRepeated(ArgumentParser parser, const char* name, int index, int* out) {
  if (!parser || !name || !out) return false;
  ParserPtr p = parser;
  Option* o = FindByTitle(p, name);
  if (!o || o->kind != kKindInt) return false;
  if (index < 0 || index >= o->rep.size) return false;
  *out = reinterpret_cast<int*>(o->rep.data)[index];
  return true;
}

bool GetRepeated(ArgumentParser parser, const char* name, int index,
                 float* out) {
  if (!parser || !name || !out) return false;
  ParserPtr p = parser;
  Option* o = FindByTitle(p, name);
  if (!o || o->kind != kKindFloat) return false;
  if (index < 0 || index >= o->rep.size) return false;
  *out = reinterpret_cast<float*>(o->rep.data)[index]; // из последовательности битов полученных из одного типа данных, считываем для другого. можно исп статик, но для показания низкоуровневости
  return true;
}

bool GetRepeated(ArgumentParser parser, const char* name, int index,
                 const char** out) {
  if (!parser || !name || !out) return false;
  ParserPtr p = parser;
  Option* o = FindByTitle(p, name);
  if (!o || o->kind != kKindString) return false;
  if (index < 0 || index >= o->rep.size) return false;
  *out = reinterpret_cast<const char**>(o->rep.data)[index];
  return true;
}

void PrintHelp(ArgumentParser parser) {
  if (!parser) return;
  ParserPtr p = parser;

  std::cout << "Usage: " << (p->program ? p->program : "program") << " [options]"; 
  if (p->pos_count > 0) {
    std::cout << " ";
    for (int i = 0; i < p->pos_count; ++i) {
      Option* o = p->positionals[i];
      if (o->nargs == kNargsZeroOrMore || o->nargs == kNargsOneOrMore) {
        std::cout << "[" << (o->title ? o->title : "arg") << "...] ";
      } else {
        std::cout << (o->title ? o->title : "arg") << " ";
      }
    }
  }
  std::cout << "\n\nOptions:\n";
  for (int i = 0; i < p->opt_count; ++i) {
    Option* o = &p->opts[i];
    if (!o->is_named) continue;
    std::cout << "  ";
    if (!IsEmptyStr(o->short_name)) std::cout << o->short_name << " ";
    if (!IsEmptyStr(o->long_name)) std::cout << o->long_name << " ";
    if (!IsEmptyStr(o->title)) std::cout << "  " << o->title;
    if (!IsEmptyStr(o->description)) std::cout << "  - " << o->description;
    std::cout << "\n";
  }
  if (p->pos_count > 0) {
    std::cout << "\nPositional:\n";
    for (int i = 0; i < p->pos_count; ++i) {
      Option* o = p->positionals[i];
      std::cout << "  " << (o->title ? o->title : "arg") << "\n";
    }
  }
} // для всех аргументов именнованных он выдает помощь(что должно быть на их месте, как принимает, что делает)

}  // namespace nargparse
