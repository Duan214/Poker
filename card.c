#include "poker.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

const char faceStr[][3] = {"3","4","5","6","7","8","9","10","J","Q","K","A","2"};
const char suitStr[][2] = {"1","2","3","4"};

// Functions related to cards
// 发牌
int getCardFaceById(int x) {
	if (x >= 0) {
		return ( x / CARD_SUIT_RANGE) % CARD_FACE_RANGE;
	}
}

int getCardSuitById(int x) {
	if (x >= 0) {
		return ( x % CARD_SUIT_RANGE + 1 );
	}
}    

void drawCards(int allCards[], int onePlayerCards[]){
    int remaining = 0;  // 剩下的牌
    for (int i = 0; i < CARD_ALL_NUM; i++){
        if (allCards[i] == 0){
        	remaining++;
		}
    }

    if (remaining < PLAYER_CARD_NUM){
        printf("Error!\n\n");
        exit(-1);
    }

    int count = 0;
    int randId; 
    while (count < PLAYER_CARD_NUM){
        randId = rand() % CARD_ALL_NUM;
        if (allCards[randId] == 0){
            onePlayerCards[count] = randId;
            allCards[randId] = 1;
            count++;
        }
    }
}

// 冒泡排序将牌按 Id 顺序排好, 将模52相同的ID放在一起
void sortCards(int onePlayerCards[]){
	int temp, isSwapped = 0;
	for (int i = 0; i < PLAYER_CARD_NUM - 1; i++){
		for (int j = PLAYER_CARD_NUM - 1; j > i; j--){
			if (onePlayerCards[j - 1] % ONE_PAIR_CARD_NUM > onePlayerCards[j] % ONE_PAIR_CARD_NUM){
				temp = onePlayerCards[j];
				onePlayerCards[j] = onePlayerCards[j - 1];
				onePlayerCards[j - 1] = temp;
				isSwapped++;
			}
		}
		
		if ( isSwapped == 0 ){      // 无交换时说明已经有序，无需再交换，减少计算量
			break;
		}
	}
}

// 对手牌进行分类，存到数组里，返回牌种类
int countCards(int onePlayerCards[], int cardFaceStat[][3]){
    for (int i = 0; i < CARD_FACE_RANGE; i++){
        cardFaceStat[i][FACESTAT_FACE] = -1;	// 出现的牌面，没有就-1
        cardFaceStat[i][FACESTAT_SEQ1] = 0;		// 出现的序号(手牌中的)，没有就0
        cardFaceStat[i][FACESTAT_COUNT] = 0;	// 出现的张数，没有就0
    }

    int count = 0;
    int tempFace = getCardFaceById(onePlayerCards[0]);
    int currFace;

    cardFaceStat[count][FACESTAT_FACE] = tempFace;
    cardFaceStat[count][FACESTAT_SEQ1] = 0;
    cardFaceStat[count][FACESTAT_COUNT] = 1;
    count++;

    for (int i = 1; i < PLAYER_CARD_NUM; i++){
        currFace = getCardFaceById(onePlayerCards[i]);
        if (currFace == tempFace){
            cardFaceStat[count - 1][FACESTAT_COUNT]++;
        }else{
            tempFace = currFace;
            cardFaceStat[count][FACESTAT_FACE] = currFace;    // 牌面
            cardFaceStat[count][FACESTAT_SEQ1] = i;           // 序号
            cardFaceStat[count][FACESTAT_COUNT] = 1;          // 张数
            count++;
        }
    }

    return count;      //最终返回的是牌种类的数量，同一类牌的数量记录在数组中了
}

// 将第一个数组赋给第二个(可用memcpy)
void cloneCards( int cardsSrc[], int cardsDst[] ) {
	for (int i = 0 ;i < PLAYER_CARD_NUM ;i++) {
		cardsDst[i] = cardsSrc[i];
	}
}

// 展示一张牌:牌面.花色
void displayOneCard(int cardId){
    int Face = getCardFaceById(cardId);
    int Suit = getCardSuitById(cardId);
    printf("%s.%d", faceStr[Face], Suit);
}

