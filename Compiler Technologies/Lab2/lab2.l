%option noyywrap

%{
    #include <stdio.h>
    #include <string.h>
    int literalCount = 0;
    char my_str[256];
%}

%%

"/*"([^*]|\*+[^*/])*\*+"/"  ;

"//"([^\n]|\\\n)*           ;

\"([^"\\\n]|\\(.|\n))*\"    {
        int len = yyleng - 2;
        literalCount++; 

        memcpy(my_str, yytext+1, len);

        int plannedIdx = 0;
        _Bool isSkipped = 0;
        for (int realIdx = 0; realIdx < len; realIdx++)
        {
            isSkipped = 0;

            if (my_str[realIdx] == '\\' && realIdx + 1 < len)
            {
                char next = my_str[realIdx + 1];

                if (next == 'n')
                {
                   my_str[plannedIdx] = '\n';
                   isSkipped = 1; 
                }
                else if (next == '\\')
                {
                    my_str[plannedIdx] = '\\';
                    isSkipped = 1;
                }
                else if (next == 't')
                {
                    my_str[plannedIdx] = '\t';
                    isSkipped = 1;
                }
                else if (next == '\"')
                {
                    my_str[plannedIdx] = '\"';
                    isSkipped = 1;
                }
                else if (next == '\n')
                {
                    realIdx++;
                    continue; 
                }
            }

            if (isSkipped)
            {
                realIdx++;
            }
            else
            {
                my_str[plannedIdx] = my_str[realIdx];
            }
            plannedIdx++;
        }
        my_str[plannedIdx] = '\0';

        printf("%s\n", my_str);
    }

.|\n                   ; 

%%

int main(void)
{
    yylex();
    printf("Count of literals: %d\n", literalCount);
    return 0;
}
