#pragma once
#include <cstddef>

namespace nargparse { // создаем фамилию по которой будем обращаться к функциям(именам) внутри этой семьи(набору фуннкций)

typedef struct ParserImpl* ArgumentParser; //задавю имя-указатель на объявление типа

enum Nargs {
  kNargsZeroOrMore = 0,
  kNargsOneOrMore = 1,
  kNargsOptional = 2,
  kNargsRequired = 3
}; //из тестов

typedef bool (*IntValidator)(const int& value); //валидаторы опять указатели на функции под шаблоны
typedef bool (*FloatValidator)(const float& value);
typedef bool (*StringValidator)(const char* const& value);

ArgumentParser CreateParser(const char* program_name); //инициализация парсера 
ArgumentParser CreateParser(const char* program_name, std::size_t max_string_len); // с доп установленной макс длиной
void FreeParser(ArgumentParser parser);

void AddFlag(ArgumentParser parser,
             const char* short_name,
             const char* long_name,
             bool* storage,
             const char* description); // перегрузка функции(от кол-ва аргументов зависит та, к которой мы общаемся)

void AddFlag(ArgumentParser parser,
             const char* short_name,
             const char* long_name,
             bool* storage,
             const char* description,
             bool default_value);

void AddArgument(ArgumentParser parser, int* storage, const char* name);

void AddArgument(ArgumentParser parser,
                 int* storage,
                 const char* name,
                 int nargs,
                 IntValidator validator = 0,
                 const char* validation_message = 0);

void AddArgument(ArgumentParser parser,
                 const char* short_name,
                 const char* long_name,
                 int* storage,
                 const char* description,
                 int nargs = kNargsOptional,
                 IntValidator validator = 0,
                 const char* validation_message = 0);

void AddArgument(ArgumentParser parser, float* storage, const char* name);

void AddArgument(ArgumentParser parser,
                 float* storage,
                 const char* name,
                 int nargs,
                 FloatValidator validator = 0,
                 const char* validation_message = 0);

void AddArgument(ArgumentParser parser,
                 const char* short_name,
                 const char* long_name,
                 float* storage,
                 const char* description,
                 int nargs = kNargsOptional,
                 FloatValidator validator = 0,
                 const char* validation_message = 0);

void AddArgument(ArgumentParser parser,
                 void* storage,
                 const char* name,
                 int nargs = kNargsRequired,
                 StringValidator validator = 0,
                 const char* validation_message = 0);

void AddArgument(ArgumentParser parser,
                 const char* short_name,
                 const char* long_name,
                 void* storage,
                 const char* description,
                 int nargs = kNargsOptional,
                 StringValidator validator = 0,
                 const char* validation_message = 0);

void AddHelp(ArgumentParser parser); // войд занчит ничего не возращает
bool Parse(ArgumentParser parser, int argc, const char* const* argv);
void PrintHelp(ArgumentParser parser);

int GetRepeatedCount(ArgumentParser parser, const char* name); // возвр тип данных инт аналогично для дургих
bool GetRepeated(ArgumentParser parser, const char* name, int index, int* out);
bool GetRepeated(ArgumentParser parser, const char* name, int index, float* out);
bool GetRepeated(ArgumentParser parser, const char* name, int index,
                 const char** out);

}  // namespace nargparse
