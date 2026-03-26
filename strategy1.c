#include "poker.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

// 规划ptrPlayer选手的牌，存在combarray中
void planCombs_basic( Player* ptrPlayer ) {
	cloneCards(ptrPlayer->cardIdPlay, ptrPlayer->cardIdPlan);   // 对cardIdPlan进行查找
	
	// 初始化combArray
	for (int i = 0; i < ARRAY_COMB_SIZE; i++) {
		ptrPlayer->combArray[i].typeId = TYPE_NULL;         // 无效组合
		ptrPlayer->combArray[i].seqNum = 0;                 // 无效组合：0张牌，最大牌面-1
		ptrPlayer->combArray[i].maxFace = -1;
		ptrPlayer->combArray[i].seqArray = NULL;
	}
	ptrPlayer->combNum = 0;
	
	Comb temp;
	
	// 1. 炸弹（从多到少）
	for (int groupSize = CARD_FACE_RANGE; groupSize >= COMB_BOMB_MIN_SIZE; groupSize--) {
		while (getMinGroup(ptrPlayer->cardIdPlan, ptrPlayer->cardFaceStat, &temp, groupSize) == 1) {
			ptrPlayer->combArray[ptrPlayer->combNum++] = temp;
			if (ptrPlayer->combNum >= ARRAY_COMB_SIZE) {
				break;
			}
		}
	}
	
	// 2.顺子(规定长度范围5-10)
	for (int seriesSize = COMB_SERIES_MAX_LENGTH ;
		 seriesSize >= COMB_SERIES_MIN_LENGTH ;seriesSize--) {
		while (getMinSeries(ptrPlayer->cardIdPlan, ptrPlayer->cardFaceStat,
							&temp, seriesSize) == 1) {
			ptrPlayer->combArray[ptrPlayer->combNum++] = temp;
			if (ptrPlayer->combNum >= ARRAY_COMB_SIZE) {
				break;
			}
		}
	}
	
	// 3. 飞机
	while (getMinPlane(ptrPlayer->cardIdPlan, ptrPlayer->cardFaceStat, &temp, 2) == 1) {
		ptrPlayer->combArray[ptrPlayer->combNum++] = temp;
		if (ptrPlayer->combNum >= ARRAY_COMB_SIZE) {
			break;
		}
	}
	
	// 4. 三带二
	while (getMinTripletTwo(ptrPlayer->cardIdPlan, ptrPlayer->cardFaceStat, &temp) == 1) {
		ptrPlayer->combArray[ptrPlayer->combNum++] = temp;
		if (ptrPlayer->combNum >= ARRAY_COMB_SIZE) {
			break;
		}
	}
	
	// 5. 三带一
	while (getMinTripletOne(ptrPlayer->cardIdPlan, ptrPlayer->cardFaceStat, &temp) == 1) {
		ptrPlayer->combArray[ptrPlayer->combNum++] = temp;
		if (ptrPlayer->combNum >= ARRAY_COMB_SIZE) {
			break;
		}
	}
	
	// 6. 连对
	while (getMinConsecutivePairs(ptrPlayer->cardIdPlan, ptrPlayer->cardFaceStat, &temp, 3) == 1) {
		ptrPlayer->combArray[ptrPlayer->combNum++] = temp;
		if (ptrPlayer->combNum >= ARRAY_COMB_SIZE) {
			break;
		}
	}
	
	// 7.多张，从3->2->1
	for (int groupSize = 3 ;groupSize >= 1 ;groupSize--) {
		while (getMinGroup(ptrPlayer->cardIdPlan, ptrPlayer->cardFaceStat,
						   &temp, groupSize) == 1) {
			ptrPlayer->combArray[ptrPlayer->combNum++] = temp;
			if (ptrPlayer->combNum >= ARRAY_COMB_SIZE) {
				break;
			}
		}
	}
}

// 为每个玩家找到组合
void planGame_strategy1( Player playerArray[] ) {
	for (int i = 0 ;i < PLAYER_NUM ;i++) {
		planCombs_basic(&playerArray[i]);
	}
}

// 拆顺子并打出后后更新手牌
void updatePlayer_strategy1( Player* ptrPlayer ) {
	// 置零玩家组合
	destroyPlayerComb(ptrPlayer);
	
	cloneCards(ptrPlayer->cardIdPlay, ptrPlayer->cardIdPlan);   // 操作plan数组
	ptrPlayer->faceNum = countCards(ptrPlayer->cardIdPlan, ptrPlayer->cardFaceStat);
	planCombs_basic(ptrPlayer);
}

// 进行对战
void playGame_strategy1( Player playerArray[], int firstPlayer) {
	int combSeq;
	int needUpdate;
	int isWin = 0;
	int playerIndex = firstPlayer;
	char currPlayer = '\0';
	Player *ptrCurrPlayer;
	Comb currComb;
	currComb.typeId = TYPE_NULL;       
	currComb.seqNum = 0;               
	currComb.maxFace = -1;
	currComb.seqArray = NULL;
	
	// 直到有人无牌可出终止
	while (isWin == 0) {
		for (int i = 0; i < PLAYER_NUM; i++) {
			if (playerArray[i].cardNum == 0) {
				isWin = 1;
				break;
			}
		}
		if (isWin == 1) {
			break;
		}
		
		ptrCurrPlayer = &playerArray[playerIndex];
		needUpdate = 0; 
		
		// 还是上一个人出牌，说明其他人都放弃，开新的一轮 
		if (currPlayer == ptrCurrPlayer->playerName) {
			destroyOneComb(&currComb);
			memset(&currComb, 0, sizeof(Comb));
		}
		
		if (currComb.typeId == TYPE_NULL) {           // 新轮次 
			combSeq = getNextComb(ptrCurrPlayer);
		} else {
			combSeq = getBiggerComb(ptrCurrPlayer, &currComb, &needUpdate);
		}
		
		if (combSeq != -1) {		
			displayPlayerPlay(ptrCurrPlayer, combSeq);
			destroyOneComb(&currComb);
			cloneOneComb(&ptrCurrPlayer->combArray[combSeq], &currComb);
			currPlayer = ptrCurrPlayer->playerName;
			playOneComb(ptrCurrPlayer, combSeq);
			
			// 出现拆牌情况,打印其新的组合序列
			if (needUpdate == 1) {
				updatePlayer_strategy1(ptrCurrPlayer);		
				displayPlayerPlan(ptrCurrPlayer);
			}
			
		} else {
			displayPlayerPlay(ptrCurrPlayer, -1);
		}
		
		playerIndex = (playerIndex + 1) % PLAYER_NUM;
		
	}
	destroyOneComb(&currComb);
	
	printf("Game is over!\n");
}

// 运行一局游戏，返回获胜者的索引（0对应Player A，1对应Player B...)
int runSingleGame_strategy1(int gameIdx, bool useSavedDeck, const char* deckFile) {
	Player playerArray[PLAYER_NUM];			// 初始化
	initializeGame(playerArray);
	
	int allCards[CARD_ALL_NUM] = {0};
	prepareGame(allCards, playerArray, useSavedDeck, deckFile, gameIdx);
	
	printf("\nGame %d\n", gameIdx + 1);
	
	printf("\nDraw results:\n");
	displayGame( playerArray, DISPLAY_CARDPLAY );
	printf("\nCount results:\n");
	displayGame( playerArray, DISPLAY_FACESTAT );
	
	planGame_strategy1(playerArray);
	
	printf("\nPlan results:\n");
	displayGame( playerArray, DISPLAY_COMBLIST);
	
	printf("\nPlay Game:\n");
	playGame_strategy1(playerArray,gameIdx % PLAYER_NUM);
	
	printf("Game results:\n");
	reportGame( playerArray );
	
	
	int winner = -1;
	for (int i = 0; i < PLAYER_NUM; i++) {
		if (playerArray[i].cardNum == 0) {
			winner = i;  // 记录获胜者索引
			break;
		}
	}
	
	for (int i = 0; i < PLAYER_NUM; i++) {	//  释放当前局的组合内存（避免泄漏）
		destroyPlayerComb(&playerArray[i]);
	}
	
	return winner;
}



