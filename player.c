#include "poker.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Functions related to one player
// 初始化选手结构体
void initializePlayer(Player* ptrPlayer, char playerName ) {
	ptrPlayer->playerName = playerName;

	memset(ptrPlayer->cardIdPlay, 0, sizeof(ptrPlayer->cardIdPlay));
    memset(ptrPlayer->cardIdPlan, 0, sizeof(ptrPlayer->cardIdPlan));

    ptrPlayer->cardNum = PLAYER_CARD_NUM;

    for (int i = 0; i < CARD_FACE_RANGE; i++){
        ptrPlayer->cardFaceStat[i][FACESTAT_FACE] = -1;		// 出现的牌面，没有就-1
        ptrPlayer->cardFaceStat[i][FACESTAT_SEQ1] = 0;		// 出现的序号(手牌中的)，没有就0
        ptrPlayer->cardFaceStat[i][FACESTAT_COUNT] = 0;		// 出现的张数，没有就0
    }

    ptrPlayer->faceNum = 0;
	
	// 先显式初始化combArray的每个元素，确保seqArray为NULL
	for (int i = 0; i < ARRAY_COMB_SIZE; i++) {
		ptrPlayer->combArray[i].typeId = TYPE_NULL;
		ptrPlayer->combArray[i].seqArray = NULL;  
		ptrPlayer->combArray[i].seqNum = 0;
		ptrPlayer->combArray[i].maxFace = -1;
	}

    for (int i = 0; i < ARRAY_COMB_SIZE; i++) {
        destroyOneComb(&ptrPlayer->combArray[i]); 
    }
    ptrPlayer->combNum = 0;
}



// 输出能打出有效组合（有牌数，有牌面）的序号(炸弹不先手出)
int getNextComb( Player* ptrPlayer ) {
	for (int i = 0; i < ptrPlayer->combNum; i++) {
        if (ptrPlayer->combArray[i].seqNum > 0
			&& ptrPlayer->combArray[i].maxFace >= 0
			&& ptrPlayer->combArray[i].typeId != TYPE_BOMB) {
            return i;
        }
    }
    return -1; 					// 无有效组合
}

// 找到比已知更大的组合（类型 + 长度相同，最大牌面更大；炸弹大过非炸弹）（typeId和seqNum相符，而maxFace更大）
// 定长的组合正常返回；顺子组合支持拆分
// 若拆分，将参数*needUpdate置为1通知调用函数要重新规划该选手的组合列表
int getBiggerComb( Player* ptrPlayer, Comb* ptrTargetComb, int *needUpdate ) {
	*needUpdate = 0;
	Comb temp;

	// 第一步：先找【同类型且更大的牌】
	for (int i = 0; i < ptrPlayer->combNum; i++) {
		temp = ptrPlayer->combArray[i];
		if (temp.typeId == TYPE_NULL) {
			continue;
		}
		
		// 同类型、同牌数、牌面更大
		if (temp.typeId == ptrTargetComb->typeId &&			
			temp.seqNum == ptrTargetComb->seqNum &&
			temp.maxFace > ptrTargetComb->maxFace) {
			return i; // 找到同类型更大牌，直接返回
		}
	}
	
	// 第二步：若没找到同类型，再找【炸弹】压制
	for (int i = 0; i < ptrPlayer->combNum; i++) {
		temp = ptrPlayer->combArray[i];
		if (temp.typeId == TYPE_BOMB && ptrTargetComb->typeId != TYPE_BOMB) {
			return i; // 找到炸弹，返回
		}
	}

    if (ptrTargetComb->typeId != TYPE_SERIES) {
    	return -1;
	}

    // 处理顺子拆牌 注：同类型的顺子已在上面返回
	int targetLen = ptrTargetComb->seqNum;          // 对象顺子的相关值
	int targetMaxFace = ptrTargetComb->maxFace;
    int purposeMaxFace, purposeMinFace;    			// 目标顺子的最大，最小牌面
    int seriesMaxFace, seriesMinFace;    			// 原顺子的最大，最小牌面
    int targetIdx = -1;
    int startIdx;         							// 目标顺子在原顺子中的起始索引

    for (int i = 0; i < ptrPlayer->combNum; i++) {
    	
    	Comb temp;
        Comb* originComb = &ptrPlayer->combArray[i];
        // 取的组合不是顺子或不满足大过对象顺子
        cloneOneComb(originComb, &temp);
        if (temp.typeId != TYPE_SERIES || temp.seqNum < targetLen || temp.maxFace <= targetMaxFace) {
            continue;
        }
        
        seriesMaxFace = temp.maxFace;
        seriesMinFace = seriesMaxFace - temp.seqNum + 1;
        purposeMaxFace = targetMaxFace + 1;                // 大过对象顺子的最小顺子
        purposeMinFace = purposeMaxFace - targetLen + 1;

		// 目标顺子超出原顺子范围
		if (purposeMinFace < seriesMinFace || purposeMaxFace > seriesMaxFace) {
    		continue;
		}

		// 目标顺子的最小值减去原顺子的最小值
		startIdx = purposeMinFace - seriesMinFace;

        // 把拆好的顺子存到temp中
        free(temp.seqArray); 
        temp.seqArray = (int*)malloc(targetLen * sizeof(int));
        if (temp.seqArray == NULL) { 
			perror("failed in getBiggerComb");
			cloneOneComb(originComb,&temp);
			destroyOneComb(&temp); 
			continue;
		}
        for (int j = 0; j < targetLen; j++) {
            temp.seqArray[j] = originComb->seqArray[startIdx + j];
        }
        temp.seqNum = targetLen;
        temp.maxFace = purposeMaxFace;

        // 更新组合中顺子
        destroyOneComb(originComb); // 初始化原来的数组（销毁）
        cloneOneComb(&temp, originComb); // 复制数组
        destroyOneComb(&temp); // 销毁temp
		
        targetIdx = i;
        *needUpdate = 1;
        break;
    }

    return targetIdx;
}

// 用于打出某个组合后的数据更新
void playOneComb( Player* ptrPlayer, int comSeq ) {
    if (ptrPlayer == NULL || comSeq < 0 || comSeq >= ptrPlayer->combNum) {
		return;
	}

	// 打出组合
    Comb *playedComb = &ptrPlayer->combArray[comSeq];
    if (playedComb->seqNum == 0 || playedComb->typeId == TYPE_NULL) {
        return;
    }

    // 将已打出的牌置为无效(-1)
    int index;
    for (int i = 0; i < playedComb->seqNum; i++) {
        index = playedComb->seqArray[i];
        if (index >= 0 && index < PLAYER_CARD_NUM) {
            ptrPlayer->cardIdPlay[index] = -1;
        }
    }

    // cardNum和combNum的统计量更新
    ptrPlayer->cardNum -= playedComb->seqNum;

    // comArray进行调整:标记该组合为无效
    destroyOneComb(playedComb);
	// 将后续组合前移，覆盖已销毁的组合
	for (int i = comSeq; i < ptrPlayer->combNum - 1; i++) {
		ptrPlayer->combArray[i] = ptrPlayer->combArray[i + 1];
	}
	// 重置最后一个组合（避免残留）
	memset(&ptrPlayer->combArray[ptrPlayer->combNum - 1], 0, sizeof(Comb));
	ptrPlayer->combNum--; // 减少组合数
}

// 初始化玩家组合体
void destroyPlayerComb( Player* ptrPlayer ) {
	if (ptrPlayer == NULL) {
        return;
    }
	
	// 初始化每一个组合
    for (int i = 0; i < ptrPlayer->combNum; i++) {
        Comb* currComb = &(ptrPlayer->combArray[i]);
        
        destroyOneComb(currComb);
    }

    ptrPlayer->combNum = 0;
}

// 展示现有的手牌
void displayPlayerCards( Player* ptrPlayer ) {
	printf("  Player_%c: [ ", ptrPlayer->playerName);
	int card_name = 0;
    for (int i = 0; i < PLAYER_CARD_NUM; i++){
    	if (ptrPlayer->cardIdPlay[i] != -1) {
    		displayOneCard(ptrPlayer->cardIdPlay[i]);
    		printf(", ");
    		card_name++;
		}
    }
    if (card_name != 0) {       // 在有手牌时才退格，以免格式出问题
    	printf("\b\b");
	}
    printf("]\n");
}

// 显示玩家的牌面统计信息
void displayPlayerStat( Player* ptrPlayer ) {
	printf("  Player_%c:  cardFaceStat\n", ptrPlayer->playerName);

    printf("      face:  [");
    for (int i = 0; i < CARD_FACE_RANGE; i++){
        int face = ptrPlayer->cardFaceStat[i][FACESTAT_FACE];
        if (face == -1){
            printf(" -,");
        }else{
            printf("%2s,", faceStr[face]);
        }
    }
    printf("\b]\n");

    printf("      seq1:  [");
    for (int i = 0; i < CARD_FACE_RANGE; i++){
        printf("%2d,", ptrPlayer->cardFaceStat[i][FACESTAT_SEQ1]);
    }
    printf("\b]\n");

    printf("     count:  [");
    for (int i = 0; i < CARD_FACE_RANGE; i++){
        printf("%2d,", ptrPlayer->cardFaceStat[i][FACESTAT_COUNT]);
    }
    printf("\b]\n");
}

// 按找到的组合数量输出组合
void displayPlayerPlan( Player* ptrPlayer ) {
	printf("  Player_%c  { ",ptrPlayer->playerName);
	for (int i = 0; i < ptrPlayer->combNum - 1; i++) {
        displayOneComb(ptrPlayer->cardIdPlan, &ptrPlayer->combArray[i]);
        printf(", ");
    }
    displayOneComb(ptrPlayer->cardIdPlan, &ptrPlayer->combArray[ptrPlayer->combNum - 1]);
    printf(" }\n");
}

// 玩家出牌或放弃(comeSeq为待打出组合体的序号)
void displayPlayerPlay( Player* ptrPlayer, int combSeq ) {
	printf("  Player_%c (%2d): ",ptrPlayer->playerName, ptrPlayer->cardNum);
    if (combSeq == -1) {
        printf("give up\n");
    } else if (combSeq >= 0 && combSeq < ptrPlayer->combNum) {
        printf("play ");
        displayOneComb(ptrPlayer->cardIdPlan, &ptrPlayer->combArray[combSeq]);
        printf("\n");
    }
}


