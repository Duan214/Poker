#include "poker.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>


// 找到玩家当前组合中最弱的组合
int getMinComb(Player* ptrPlayer) {
	// 1. 入参校验：空指针/无组合直接返回-1（无牌可出）
	if (ptrPlayer == NULL || ptrPlayer->combNum == 0) {
		return -1;
	}
	
	int minIndex = 0; // 初始化为第一个组合
	Comb* minComb = &ptrPlayer->combArray[0]; // 初始最小组合
	
	// 2. 遍历所有组合，找到“最小”的组合（核心逻辑）
	for (int i = 1; i < ptrPlayer->combNum; i++) {
		Comb* currComb = &ptrPlayer->combArray[i];
		if (currComb->seqArray == NULL || currComb->seqNum == 0) {
			continue;
		}
		// 先按“组合类型优先级”判断（单张 < 对子 < 三带一 < 顺子 < 炸弹）
		// 类型越弱，优先级越高（越先选）
		if ((getCombTypePriority(currComb->typeId) < getCombTypePriority(minComb->typeId)) && getCombTypePriority(currComb->typeId) != 0) {
			minIndex = i;
			minComb = currComb;
		}
		// 若类型相同，按“最大牌面（maxFace）”判断（越小越优先）
		else if (getCombTypePriority(currComb->typeId) == getCombTypePriority(minComb->typeId)) {
			if (currComb->maxFace < minComb->maxFace) {
				minIndex = i;
				minComb = currComb;
			}
			// 若maxFace也相同，按“组合长度（seqNum）”判断（越短越优先）
			else if (currComb->maxFace == minComb->maxFace && currComb->seqNum < minComb->seqNum) {
				minIndex = i;
				minComb = currComb;
			}
		}
	}
	
	// 3. 返回最小组合的索引
	return minIndex;
}

// 辅助函数：定义组合类型的“优先级数值”（数值越小，类型越弱/越优先选）
int getCombTypePriority(int typeId) {
	switch (typeId) {
		case TYPE_SINGLE:           return 1;
		case TYPE_PAIR:             return 2;
		case TYPE_TRIPLET:			return 3;
		case TYPE_CONSECUTIVE_PAIRS:return 4;
		case TYPE_TRIPLET_ONE:      return 5;
		case TYPE_TRIPLET_TWO:      return 6;
		case TYPE_SERIES:           return 7;
		case TYPE_PLANE:            return 8;
		case TYPE_BOMB:           	return 9;
		default:                   	return 0;
	}
}

// 根据对手出牌强度 + 自身牌型价值动态调整
int getBiggerComb_strategy3(Player* ptrPlayer, Comb* ptrTargetComb, int* needUpdate, Player playerArray[]) {
	if (ptrPlayer->playerName != 'A') { // 其他玩家用原逻辑
		return getBiggerComb(ptrPlayer, ptrTargetComb, needUpdate);
	}
	
	*needUpdate = 0;
	Comb temp;
	
	// 第一步：判断对手出牌强度（定义：大牌=炸弹/长顺子≥8张/飞机；小牌=其他）
	bool isTargetBig = false;
	if (ptrTargetComb->typeId == TYPE_BOMB || 
		(ptrTargetComb->typeId == TYPE_SERIES && ptrTargetComb->seqNum >= 8) || 
		ptrTargetComb->typeId == TYPE_PLANE) {
		isTargetBig = true;
	}
	
	// 第二步：对手出大牌→优先用炸弹压制
	if (isTargetBig) {
		for (int i = 0; i < ptrPlayer->combNum; i++) {
			temp = ptrPlayer->combArray[i];
			// 用炸弹压非炸弹大牌
			if ((temp.typeId == TYPE_BOMB && ptrTargetComb->typeId != TYPE_BOMB) ) {
				return i;
			}
		}
	}
	
	// 第三步：对手出小牌→优先用同类型大牌压制，不浪费关键牌
	for (int i = 0; i < ptrPlayer->combNum; i++) {
		temp = ptrPlayer->combArray[i];
		if (temp.typeId == ptrTargetComb->typeId && 
			temp.seqNum == ptrTargetComb->seqNum && 
			temp.maxFace > ptrTargetComb->maxFace) {
			return i;
		}
	}
	
	// 第四步：同类型压不住→顺子能否拆牌；仅对手快赢时用炸弹，否则弃牌
	if (ptrTargetComb->typeId == TYPE_SERIES) {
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
				destroyOneComb(&temp);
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
			
			if (startIdx < 0 || (startIdx + targetLen) > originComb->seqNum) {
				destroyOneComb(&temp);
				continue;
			}
			
			// 把拆好的顺子存到temp中
			free(temp.seqArray); 
			temp.seqArray = (int*)malloc(targetLen * sizeof(int));
			if (temp.seqArray == NULL) { 
				perror("failed in getBiggerComb");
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
	} else {
		bool isOpponentAlmostWin = false;
		int currPlayerIdx = ptrPlayer - playerArray;
		for (int i = 0; i < PLAYER_NUM; i++) {
			if (i != currPlayerIdx && playerArray[i].cardNum <= 3) {
				isOpponentAlmostWin = true;
				break;
			}
		}
		
		if (isOpponentAlmostWin) {
			for (int i = 0; i < ptrPlayer->combNum; i++) {
				temp = ptrPlayer->combArray[i];
				if (temp.typeId == TYPE_BOMB) {
					return i;
				}
			}
		}
	}
	
	return -1; // 实在压不住才弃牌
}

// 留关键牌应对收尾，优先跑小牌
int getNextComb_strategy3(Player* ptrPlayer, Player playerArray[]) {
	if (ptrPlayer->playerName != 'A') {
		return getNextComb(ptrPlayer); // 其他玩家用原逻辑
	}
	
	int handCount = ptrPlayer->cardNum;
	int keyCombIndex = -1;      // 关键牌（炸弹、长顺子≥7张）
	int midBigCombIndex = -1;   // 中大牌（控场用：中等顺子5、99-QQ）
	int smallCombIndex = -1;    // 小牌（≤8的单张/对子/短顺子）
	
	// 第一步：识别各种牌组合
	// 1. 大牌 炸蛋、长顺子（≥7张）、大三带二,三带一（maxFace≥12，即K以上）
	for (int i = ptrPlayer->combNum - 1; i >= 0; i--) {
		Comb* comb = &ptrPlayer->combArray[i];
		bool isKeyComb = (comb->typeId == TYPE_BOMB) ||
		(comb->typeId == TYPE_SERIES && comb->seqNum >= 7) ||
		(comb->typeId == TYPE_TRIPLET_TWO && comb->maxFace >= 12) ||
		(comb->typeId == TYPE_TRIPLET_ONE && comb->maxFace >= 12);
		
		if (isKeyComb) {
			keyCombIndex = i;
			continue;
		}
		
		// 2. 中大牌 控场用
		bool isMidBigComb = false;
		// 中等顺子：长度5-6，maxFace >= 10
		if (comb->typeId == TYPE_SERIES && comb->seqNum >= 5 && comb->seqNum <= 6 && comb->maxFace >= 10) {
			isMidBigComb = true;
		}
		// 中等对子：>= 99
		else if (comb->typeId == TYPE_PAIR && comb->maxFace >= 9) {
			isMidBigComb = true;
		}
		// 三带一：999-QQQ + 单张
		else if (comb->typeId == TYPE_TRIPLET_ONE && comb->maxFace >= 9 && comb->maxFace <= 11) {
			isMidBigComb = true;
		}
		// 三带一：999-QQQ 
		else if (comb->typeId == TYPE_TRIPLET_TWO && comb->maxFace >= 9 && comb->maxFace <= 11) {
			isMidBigComb = true;
		}
		if (isMidBigComb) {
			midBigCombIndex = i;
			continue;
		}
		
		// 3. 小牌：≤8的对子/顺子
		bool isSmallComb = (comb->typeId == TYPE_SERIES && comb->seqNum >= 5 && comb->seqNum <= 6 && comb->maxFace <= 9) ||
		(comb->typeId == TYPE_TRIPLET_ONE && comb->maxFace <= 8) ||
		(comb->typeId == TYPE_TRIPLET_TWO && comb->maxFace <= 8) ||
		(comb->typeId == TYPE_PAIR && comb->maxFace <= 8) ||
		(comb->typeId == TYPE_SINGLE && comb->maxFace <= 8);
		if (isSmallComb) {
			smallCombIndex = i;
		}
	}
	
	// 第二步：前期（手牌>8张）
	if (handCount > 8) {
		if (smallCombIndex != -1) {
			return smallCombIndex; // 优先中大牌
		} else if (midBigCombIndex != -1) {
			return midBigCombIndex; // 无中大牌时出小牌
		}
	}
	
	// 第三步：中期（8≥手牌≥4张）→ 若对手有快出完的，出关键牌压制；否则继续出小牌
	if (handCount >=4 && handCount <=8) {
		// 检查对手是否有手牌≤5张的
		bool hasOpponentAlmostWin = false;
		int currPlayerIdx = ptrPlayer - playerArray; // 计算当前玩家的索引
		if (currPlayerIdx < 0 || currPlayerIdx >= PLAYER_NUM) {
			return -1; 
		}
		for (int i = 0; i < PLAYER_NUM; i++) {
			if (i != currPlayerIdx && playerArray[i].cardNum <= 5) { // 排除自己，遍历其他玩家
				hasOpponentAlmostWin = true;
				break;
			}
		}
		if (hasOpponentAlmostWin && keyCombIndex != -1) {
			return keyCombIndex;
		} else if (midBigCombIndex != -1) {
			return midBigCombIndex;
		} else if (smallCombIndex != -1) {
			return smallCombIndex;
		}
		
	}
	
	// 第四步：后期（手牌≤3张）→ 出关键牌或能一次性出完的组合
	if (handCount <=3) {
		int fallbackIdx = -1;
		if (keyCombIndex != -1) {
			fallbackIdx = keyCombIndex;
		} else if (midBigCombIndex != -1) {
			fallbackIdx = midBigCombIndex;
		} else {
			fallbackIdx = getMinComb(ptrPlayer); 
		}
		return (fallbackIdx != -1) ? fallbackIdx : -1; // 无有效组合返回-1
	}
	
	return getMinComb(ptrPlayer);
}

// 主动拆牌应对对手
void updatePlayer_strategy3(Player* ptrPlayer) {
	if (ptrPlayer->playerName != 'A') {
		destroyPlayerComb(ptrPlayer);
		cloneCards(ptrPlayer->cardIdPlay, ptrPlayer->cardIdPlan);
		ptrPlayer->faceNum = countCards(ptrPlayer->cardIdPlan, ptrPlayer->cardFaceStat);
		planCombs_basic(ptrPlayer);
		return;
	}
	
	// A的拆牌逻辑：判断是否需要主动拆牌
	bool needActiveSplit = false;
	int singleBigCount = 0; // 大牌单张数（A、2）
	int lowValuePairCount = 0; // 小对子数（≤8）
	
	// 统计当前单张和小对子
	for (int i = 0; i < ptrPlayer->combNum; i++) {
		Comb* comb = &ptrPlayer->combArray[i];
		if (comb->typeId == TYPE_SINGLE) {
			int face = comb->maxFace;
			if (face >= 10) { 
				singleBigCount++;
			}
		} else if (comb->typeId == TYPE_PAIR && comb->maxFace <= 6) {
			lowValuePairCount++;
		}
	}
	
	// 主动拆牌条件：大牌单张≥2，且有小对子可拆
	if (singleBigCount >= 2 && lowValuePairCount >=1) {
		needActiveSplit = true;
	}
	
	// 拆牌：拆小对子，生成单张+其他组合
	if (needActiveSplit) {
		destroyPlayerComb(ptrPlayer);
		cloneCards(ptrPlayer->cardIdPlay, ptrPlayer->cardIdPlan);
		ptrPlayer->faceNum = countCards(ptrPlayer->cardIdPlan, ptrPlayer->cardFaceStat);
		
		// 临时组合数组：优先保留大牌组合，拆小对子为单张
		Comb* tempCombs = (Comb*)calloc(ARRAY_COMB_SIZE, sizeof(Comb));
		if (tempCombs == NULL) {
			perror("calloc tempCombs failed");
			return;
		}
		int tempCombNum = 0;
		bool hasSplit = false;
		
		for (int i = 0; i < ptrPlayer->combNum; i++) {
			Comb* comb = &ptrPlayer->combArray[i];
			if (!hasSplit && comb->typeId == TYPE_PAIR && comb->maxFace <= 6) {
				// 拆小对子为两个单张
				for (int j = 0; j < comb->seqNum; j++) {
					tempCombs[tempCombNum] = (Comb){
						.typeId = TYPE_SINGLE,
						.seqNum = 1,
						.maxFace = comb->maxFace,
						.seqArray = (int*)malloc(sizeof(int)),
					};
					tempCombs[tempCombNum].seqArray[0] = comb->seqArray[j];
					tempCombNum++;
				}
				destroyOneComb(comb);
				hasSplit = true;
			} else {
				
				// 保留其他组合：将原deepCopyComb替换为内联深拷贝逻辑
				Comb* dest = &tempCombs[tempCombNum];  // 目标：临时组合数组的当前位置
				const Comb* src = comb;                // 源：原组合
				
				// 1. 先释放目标原有seqArray的内存（防止泄漏）
				if (dest->seqArray != NULL) {
					free(dest->seqArray);
					dest->seqArray = NULL;
				}
				// 2. 复制基础字段（类型、牌数、最大牌面）
				dest->typeId = src->typeId;
				dest->seqNum = src->seqNum;
				dest->maxFace = src->maxFace;
				// 3. 深拷贝动态数组seqArray（核心：重新分配内存+复制内容）
				if (src->seqArray != NULL && src->seqNum > 0) {
					dest->seqArray = (int*)malloc(sizeof(int) * src->seqNum);
					if (dest->seqArray == NULL) {
						perror("deep copy failed: malloc for seqArray");
						dest->seqNum = 0; // 分配失败时置空，避免后续错误
						tempCombNum--; // 减少计数，跳过该无效组合
						continue;
					} else {
						memcpy(dest->seqArray, src->seqArray, sizeof(int) * src->seqNum);
					}
				} else {
					dest->seqArray = NULL; // 源无seqArray，目标也置空
				}
				
				tempCombNum++;
			}
		}
		
		// 替换为拆牌后的组合
		bool memcpySuccess = true;
		if (tempCombNum > ARRAY_COMB_SIZE) { // 容量不足，标记失败
			memcpySuccess = false;
			perror("tempCombNum exceed ARRAY_COMB_SIZE");
		} else {
			memcpy(ptrPlayer->combArray, tempCombs, sizeof(Comb)*tempCombNum);
		}
		
		if (!memcpySuccess) {
			for (int k = 0; k < tempCombNum; k++) {
				destroyOneComb(&tempCombs[k]);
			}
		} else {
			// 即使memcpy成功，也要释放未使用的tempCombs元素
			for (int k = tempCombNum; k < ARRAY_COMB_SIZE; k++) {
				destroyOneComb(&tempCombs[k]);
			}
		}
		free(tempCombs);
		ptrPlayer->combNum = tempCombNum;
	} else {
		// 不需要主动拆牌，用原策略
		destroyPlayerComb(ptrPlayer);
		cloneCards(ptrPlayer->cardIdPlay, ptrPlayer->cardIdPlan);
		ptrPlayer->faceNum = countCards(ptrPlayer->cardIdPlan, ptrPlayer->cardFaceStat);
		planCombs_strategy2(ptrPlayer);
	}
}

// 为每个玩家找到组合
void planGame_strategy3( Player playerArray[] ) {
	planCombs_strategy2(&playerArray[0]);
	for (int i = 1 ;i < PLAYER_NUM ;i++) {
		planCombs_basic(&playerArray[i]);
	}
}

// 进行对战
void playGame_strategy3( Player playerArray[], int firstPlayer) {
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
			currComb.seqArray = NULL; // 显式置空
			currComb.typeId = TYPE_NULL;
			currComb.maxFace = -1;
		}
		
		if (currComb.typeId == TYPE_NULL) {           // 新轮次 
			combSeq = getNextComb_strategy3(ptrCurrPlayer, playerArray);
			if (ptrCurrPlayer->playerName == 'A' && combSeq != -1) {
				printf("**");
			}
		} else {
			combSeq = getBiggerComb_strategy3(ptrCurrPlayer, &currComb, &needUpdate, playerArray);
			if (ptrCurrPlayer->playerName == 'A' && combSeq != -1) {
				printf("**");
			}
		}
		
		if (combSeq != -1) {		
			displayPlayerPlay(ptrCurrPlayer, combSeq);
			destroyOneComb(&currComb);
			cloneOneComb(&ptrCurrPlayer->combArray[combSeq], &currComb);
			currPlayer = ptrCurrPlayer->playerName;
			playOneComb(ptrCurrPlayer, combSeq);
			
			// 出现拆牌情况,打印其新的组合序列
			if (needUpdate == 1) {
				updatePlayer_strategy3(ptrCurrPlayer);		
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
int runSingleGame_strategy3(int gameIdx, bool useSavedDeck, const char* deckFile) {
	Player playerArray[PLAYER_NUM];			// 初始化
	initializeGame(playerArray);
	
	int allCards[CARD_ALL_NUM] = {0};
	prepareGame(allCards, playerArray, useSavedDeck, deckFile, gameIdx);
	
	printf("\nGame %d\n", gameIdx + 1);
	
	printf("\nDraw results:\n");
	displayGame( playerArray, DISPLAY_CARDPLAY );
	printf("\nCount results:\n");
	displayGame( playerArray, DISPLAY_FACESTAT );
	
	planGame_strategy3(playerArray);
	
	printf("\nPlan results:\n");
	displayGame( playerArray, DISPLAY_COMBLIST);
	
	printf("\nPlay Game:\n");
	playGame_strategy3(playerArray,gameIdx % PLAYER_NUM);
	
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
