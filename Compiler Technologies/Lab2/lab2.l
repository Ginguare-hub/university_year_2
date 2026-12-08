%option noyywrap

%{
    int literalCount = 0;
%}

%%

"/*"([^*]|\*+[^*/])*\*+"/"  ;

"//"([^\n]|\\\n)*           ;

\"([^"\\\n]|\\(.|\n))*\"    {
        literalCount++; 
        printf("%.*s\n", yyleng-2, yytext+1); 
    }

.|\n                   ;

%%

int main(void)
{
    yylex();
    printf("Count of literals: %d\n", literalCount);
    return 0;
}