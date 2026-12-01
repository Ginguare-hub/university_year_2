#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <locale.h>

#define STATES_COUNT 4
#define CHAR_TYPES_COUNT 3

#define BUFF_SIZE 256

enum charType
{
    ctUnknown = 0,
    ctQuote = 1,
    ctAnyExceptQuote = 2
};

const int isFinalState[STATES_COUNT] = {0, 0, 0, 1};

const int states[STATES_COUNT][CHAR_TYPES_COUNT] = {
    {0, 0, 0}, // состояние ошибки
    {0, 2, 0},
    {0, 3, 2},
    {0, 2, 0}};

char *getString(void)
{
    char *result = NULL;
    char buffer[BUFF_SIZE];

    printf("Введите строку: ");

    if (fgets(buffer, sizeof(buffer), stdin) != NULL)
    {
        buffer[strcspn(buffer, "\n")] = '\0';
        result = malloc((strlen(buffer) + 1));
        strcpy(result, buffer);
    }
    else
    {
        printf("ОШИБКА: чтение строки\n");
    }

    return result;
}

int getCharType(char c)
{
    if (c == '\'')
    {
        return ctQuote;
    }
    else
    {
        if ((c >= ' ') && (c <= '~'))
        {
            return ctAnyExceptQuote;
        }
    }
    return ctUnknown;
}

int isCorrectLiteral(char *text)
{
    int state = 1;
    _Bool isCorrect = 0;

    for (int i = 0; text[i] != '\0'; i++)
    {
        state = states[state][getCharType(text[i])];
        if (state == 0)
        {
            return 0;
        }
    }

    isCorrect = isFinalState[state];
    return isCorrect;
}

// void findLiterals(char *text)
// {
//     int state = 0, literalsCount = 0;
//     int validCharLen = 0;

//     int i = 0;
//     while (text[i] != '\0')
//     {
//         if (getCharType(text[i]) == ctQuote)
//         {
//             state = 1;
//             validCharLen = 0;

//             _Bool isValid = 0;
//             for (int j = i; text[j] != '\0'; j++)
//             {
//                 state = states[state][getCharType(text[j])];
//                 validCharLen++;

//                 if (state == 0)
//                 {
//                     validCharLen = 0;
//                     break;
//                 }

//                 if (isFinalState[state] == 1)
//                 {
//                     printf("[%d] %.*s\n", i, validCharLen, &text[i]);
//                     i = i + validCharLen;
//                     literalsCount++;
//                 }
//             }

//             if (isValid)
//             {
//                 printf("%.*s\n", validCharLen, &text[i]);
//                 i = i + validCharLen;
//                 literalsCount++;
//             }
//         }

//         i++;
//     }
//     printf("Количество найденных подстрок: %d", literalsCount);
// }

void findLiterals(char *text)
{
    int state = 0, literalsCount = 0;
    int validCharLen = 0;

    for (int i = 0; text[i] != '\0'; i++)
    {
        if (getCharType(text[i]) == ctQuote)
        {
            state = 1;
            validCharLen = 0;

            for (int j = i; text[j] != '\0'; j++)
            {
                state = states[state][getCharType(text[j])];
                validCharLen++;

                if (state == 0)
                {
                    break;
                }

                if (isFinalState[state] == 1)
                {
                    printf("%d. [%d] %.*s\n", literalsCount + 1, i, validCharLen, &text[i]);
                    literalsCount++;
                }
            }
        }
    }

    printf("Количество найденных подстрок: %d\n", literalsCount);

    if (literalsCount > 0)
    {
        printf("В квадратных скобках записан индекс первой кавычки\n");
    }
}

int scanInt(const int MIN_NUMBER, const int MAX_NUMBER, const char myString[])
{
    _Bool isIncorrect;
    int number;
    char ch;

    isIncorrect = 0;
    number = 0;
    ch = 0;

    do
    {
        printf(myString);
        isIncorrect = 0;

        if (scanf("%d%c", &number, &ch) == 0 || !(isspace(ch) || ch == EOF))
        {
            isIncorrect = 1;
            printf("Некорректный ввод, повторите попытку\n");
            while (getchar() != '\n')
            {
            };
        }

        if (!isIncorrect && ((number < MIN_NUMBER) || (number > MAX_NUMBER)))
        {
            isIncorrect = 1;
            printf("Число должно входить в диапазон [%d,%d]\n", MIN_NUMBER, MAX_NUMBER);
        }

    } while (isIncorrect);

    return number;
}

void showMenu()
{
    printf("\n === Функции ===\n\
1. Проверка корректности строки\n\
2. Поиск корректных литералов в строке\n\
0. Выход\n");
}

int main(void)
{
    setlocale(LC_ALL, "ru.UTF-8");
    int option = -1;

    printf("Программа реализует распознавание и поиск строковых литералов языка Pascal\n");

    while (option != 0)
    {
        showMenu();
        option = scanInt(0, 2, "> ");

        if (option == 1)
        {
            char *text = getString();
            if (isCorrectLiteral(text))
            {
                printf("%s - является корректным строковым литералом языка Pascal\n", text);
            }
            else
            {
                printf("%s - НЕ является корректным строковым литералом языка Pascal\n", text);
            }
        }
        else
        {
            if (option == 2)
            {
                char *text = getString();
                findLiterals(text);
            }
        }
    }
    return 0;
}
