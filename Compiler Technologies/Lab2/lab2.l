%option noyywrap

%{
    #include <string.h>
    int literalCount = 0;
    char my_str[256];
%}

%%

"/*"([^*]|\*+[^*/])*\*+"/"  ;

"//"([^\n]|\\\n)*           ;

\"([^"\\\n]|\\(.|\n))*\"    {  
        literalCount++; 

        memcpy(my_str, yytext+1, yyleng-2);

        int plannedIdx = 0;
        _Bool isSkipped = 0;
        for (int realIdx = 0; realIdx < yyleng-2; realIdx++)
        {
            isSkipped = 0;

            if (my_str[realIdx] == '\\')
            {
                if (my_str[realIdx+1] == 'n')
                {
                   my_str[plannedIdx] = '\n';
                   isSkipped = 1; 
                }

                if (my_str[realIdx+1] == '\\')
                {
                    my_str[plannedIdx] = '\\';
                    isSkipped = 1;
                }

                if (my_str[realIdx+1] == 't')
                {
                    my_str[plannedIdx] = '\t';
                    isSkipped = 1;
                }

                if (my_str[realIdx+1] == '\"')
                {
                    my_str[plannedIdx] = '\"';
                    isSkipped = 1;
                }

                if (my_str[realIdx+1] == '\n')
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
