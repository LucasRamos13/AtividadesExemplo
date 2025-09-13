//Recebe uma string de até 150 caracteres e responde com uma contagem de vogais e uma versão invertida (no quesito maiúscula e minúscula)
//Entrada: String
//Saída: número de vogais e String invertida

#include<stdio.h>
#include<string.h>

#define TAMSTRING 150
int main(){

    char vet[TAMSTRING], temp[TAMSTRING];
    int i=0, vogais=0;
    gets(vet);

    strcpy(temp, vet);
    strlwr(vet);
    for(;i<=TAMSTRING;i++){
        if(vet[i] == 'a' || vet[i] == 'e' || vet[i] == 'i' || vet[i] == 'o' || vet[i] == 'u'){
            vogais++;
        }
        if (islower(temp[i])){
            temp[i] = toupper(temp[i]);
        }else if (isupper(temp[i])){
            temp[i] = tolower(temp[i]);
            }
    }
    printf("\n\n%d", vogais);
    printf("\n\n%s", temp);


return 0;}
