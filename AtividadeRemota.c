//Recebe até 100 números (parando com -1) e responde com a média, a quantidade de valores maiores que a média,
//a média dos números maiores que média, a quantidade de valores menores que a média, a média dos números menores que média
//Entrada: até 100 números
//Saída: média, quantidade > média, quantidade < média, média de > média, média de < média

#include<stdio.h>

int main()
{

    //valores de i são, respectivamente, 2 contagens para arco for, número de acima da média, número de abaixo da média (contando o -1)
    int vet[100], i[3]= {0,0,0,0}, num=0;
    //média salva como. respectivamente, média total, média dos acima da média total, média dos abaixo da média total
    float medias[3]= {0,0,0};

    do
    {
        vet[i[0]] = num;
        i[0]++;
        medias[0] += num;
        printf("\nDigite um numero (\"-1\" serve para parar): ");
        scanf("%d", &num);
    }
    while(num!=-1);
    printf("\nA media U dos valores informados: %f", medias[0]/(i[0]-1));

    for(; i[1]<=(i[0]-1); i[1]++)
    {
        if(vet[i[1]]>medias[0]/(i[0]-1))
        {
            medias[1] += vet[i[1]];
            i[2]++;
        }
        if(vet[i[1]]<medias[0]/(i[0]-1))
        {
            medias[2] += vet[i[1]];
            i[3]++;
        }
    }
    printf("\nNumero de valores acima da media: %d", i[2]);
    printf("\nNumero de valores abaixo da media: %d", i[3]-1);
    printf("\nA media dos valores acima da media: %f", medias[1]/i[2]);
    printf("\nA media dos valores abaixo da media: %f", medias[2]/(i[3]-1));

    return 0;
}
