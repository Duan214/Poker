#include "poker.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

// 计算当前组合已用的总牌数
static int sumCombCards(Comb* combArray, int combNum) {
	int sum = 0;
	for (int i = 0; i < combNum; i++) {
		sum += combArray[i].seqNum;
	}
	return sum;
}

// 辅助函数：释放回溯上下文的最优解内存
static void destroyBestCombArray(BacktrackContext* ctx) {
	for (int i = 0; i < ctx->bestCombNum; i++) {
		destroyOneComb(&ctx->bestCombArray[i]);
		// 重置为初始状态，避免野指针
		memset(&ctx->bestCombArray[i], 0, sizeof(Comb));
	}
	ctx->bestCombNum = 0;
	ctx->bestSingleCount = PLAYER_CARD_NUM;
}

// 辅助函数：深拷贝单个组合
static void deepCopyComb(Comb* dest, const Comb* src) {
	memset(dest, 0, sizeof(Comb));
	dest->typeId = src->typeId;
	dest->seqNum = src->seqNum;
	dest->maxFace = src->maxFace;
	// 仅当src有有效seqArray时才拷贝
	if (src->seqArray != NULL && src->seqNum > 0) {
		dest->seqArray = (int*)malloc(sizeof(int) * src->seqNum);
		memcpy(dest->seqArray, src->seqArray, sizeof(int) * src->seqNum);
	} else {
		dest->seqArray = NULL;
	}
}

// 递归回溯函数（标准C独立函数，通过上下文访问所有状态）
static void backtrack(BacktrackContext* ctx) {
	// 1. 计算当前单张数（仅用于最优解判断，不提前更新）
	int currentUsed = sumCombCards(ctx->tempCombArray, ctx->tempCombNum);
	int currentSingle = ctx->totalCards - currentUsed;
	
	// 2. 递归终止条件：无牌可组合（此时才更新最优解）
	if (currentUsed >= ctx->totalCards || ctx->tempCombNum >= ARRAY_COMB_SIZE) {
		// 仅当当前路径更优时，才更新最优解
		if (currentSingle < ctx->bestSingleCount || 
			(currentSingle == ctx->bestSingleCount && ctx->tempCombNum < ctx->bestCombNum)) {
			destroyBestCombArray(ctx);
			ctx->bestSingleCount = currentSingle;
			ctx->bestCombNum = ctx->tempCombNum;
			for (int i = 0; i < ctx->tempCombNum; i++) {
				deepCopyComb(&ctx->bestCombArray[i], &ctx->tempCombArray[i]);
			}
		}
		return;
	}
	
	// 3. 临时变量：保存当前牌组状态（每次尝试组合前都要保存）
	int backupCardIdPlan[PLAYER_CARD_NUM];
	int backupCardFaceStat[CARD_FACE_RANGE][3];
	Comb temp = {0};
	
	// 4. 按优先级尝试每种组合类型（单次尝试，而非while循环）
	// 4.1 炸弹（优先尝试高价值组合，减少单张）
	if (getMinGroup(ctx->player->cardIdPlan, ctx->player->cardFaceStat, &temp, 4) == 1) {
		// 保存当前牌组状态（生成组合前的原始状态）
		memcpy(backupCardIdPlan, ctx->player->cardIdPlan, sizeof(backupCardIdPlan));
		memcpy(backupCardFaceStat, ctx->player->cardFaceStat, sizeof(backupCardFaceStat));
		
		// 做出选择：加入当前组合
		deepCopyComb(&ctx->tempCombArray[ctx->tempCombNum], &temp);
		ctx->tempCombNum++;
		
		// 递归探索剩余牌
		backtrack(ctx);
		
		// 回溯：撤销选择
		ctx->tempCombNum--;
		destroyOneComb(&ctx->tempCombArray[ctx->tempCombNum]);
		memset(&ctx->tempCombArray[ctx->tempCombNum], 0, sizeof(Comb));
		
		// 恢复牌组状态（关键！把消耗的牌加回来）
		memcpy(ctx->player->cardIdPlan, backupCardIdPlan, sizeof(backupCardIdPlan));
		memcpy(ctx->player->cardFaceStat, backupCardFaceStat, sizeof(backupCardFaceStat));
		
		// 销毁临时组合
		destroyOneComb(&temp);
	}
	
	// 4.2 飞机（单次尝试）
	memset(&temp, 0, sizeof(temp));
	if (getMinPlane(ctx->player->cardIdPlan, ctx->player->cardFaceStat, &temp, 2) == 1) {
		memcpy(backupCardIdPlan, ctx->player->cardIdPlan, sizeof(backupCardIdPlan));
		memcpy(backupCardFaceStat, ctx->player->cardFaceStat, sizeof(backupCardFaceStat));
		
		deepCopyComb(&ctx->tempCombArray[ctx->tempCombNum], &temp);
		ctx->tempCombNum++;
		backtrack(ctx);
		ctx->tempCombNum--;
		destroyOneComb(&ctx->tempCombArray[ctx->tempCombNum]);
		memset(&ctx->tempCombArray[ctx->tempCombNum], 0, sizeof(Comb));
		
		memcpy(ctx->player->cardIdPlan, backupCardIdPlan, sizeof(backupCardIdPlan));
		memcpy(ctx->player->cardFaceStat, backupCardFaceStat, sizeof(backupCardFaceStat));
		destroyOneComb(&temp);
	}
	
	// 4.3 顺子（单次尝试）
	memset(&temp, 0, sizeof(temp));
	for (int seriesSize = COMB_SERIES_MAX_LENGTH; seriesSize >= COMB_SERIES_MIN_LENGTH; seriesSize--) {
		if (getMinSeries(ctx->player->cardIdPlan, ctx->player->cardFaceStat, &temp, seriesSize) == 1) {
			memcpy(backupCardIdPlan, ctx->player->cardIdPlan, sizeof(backupCardIdPlan));
			memcpy(backupCardFaceStat, ctx->player->cardFaceStat, sizeof(backupCardFaceStat));
			
			deepCopyComb(&ctx->tempCombArray[ctx->tempCombNum], &temp);
			ctx->tempCombNum++;
			backtrack(ctx);
			ctx->tempCombNum--;
			destroyOneComb(&ctx->tempCombArray[ctx->tempCombNum]);
			memset(&ctx->tempCombArray[ctx->tempCombNum], 0, sizeof(Comb));
			
			memcpy(ctx->player->cardIdPlan, backupCardIdPlan, sizeof(backupCardIdPlan));
			memcpy(ctx->player->cardFaceStat, backupCardFaceStat, sizeof(backupCardFaceStat));
			destroyOneComb(&temp);
			break; // 选最长的顺子，单次尝试
		}
	}
	
	// 4.4 三带二（单次尝试）
	memset(&temp, 0, sizeof(temp));
	if (getMinTripletTwo(ctx->player->cardIdPlan, ctx->player->cardFaceStat, &temp) == 1) {
		memcpy(backupCardIdPlan, ctx->player->cardIdPlan, sizeof(backupCardIdPlan));
		memcpy(backupCardFaceStat, ctx->player->cardFaceStat, sizeof(backupCardFaceStat));
		
		deepCopyComb(&ctx->tempCombArray[ctx->tempCombNum], &temp);
		ctx->tempCombNum++;
		backtrack(ctx);
		ctx->tempCombNum--;
		destroyOneComb(&ctx->tempCombArray[ctx->tempCombNum]);
		memset(&ctx->tempCombArray[ctx->tempCombNum], 0, sizeof(Comb));
		
		memcpy(ctx->player->cardIdPlan, backupCardIdPlan, sizeof(backupCardIdPlan));
		memcpy(ctx->player->cardFaceStat, backupCardFaceStat, sizeof(backupCardFaceStat));
		destroyOneComb(&temp);
	}
	
	// 4.5 三带一（单次尝试）
	memset(&temp, 0, sizeof(temp));
	if (getMinTripletOne(ctx->player->cardIdPlan, ctx->player->cardFaceStat, &temp) == 1) {
		memcpy(backupCardIdPlan, ctx->player->cardIdPlan, sizeof(backupCardIdPlan));
		memcpy(backupCardFaceStat, ctx->player->cardFaceStat, sizeof(backupCardFaceStat));
		
		deepCopyComb(&ctx->tempCombArray[ctx->tempCombNum], &temp);
		ctx->tempCombNum++;
		backtrack(ctx);
		ctx->tempCombNum--;
		destroyOneComb(&ctx->tempCombArray[ctx->tempCombNum]);
		memset(&ctx->tempCombArray[ctx->tempCombNum], 0, sizeof(Comb));
		
		memcpy(ctx->player->cardIdPlan, backupCardIdPlan, sizeof(backupCardIdPlan));
		memcpy(ctx->player->cardFaceStat, backupCardFaceStat, sizeof(backupCardFaceStat));
		destroyOneComb(&temp);
	}
	
	// 4.6 连对（单次尝试）
	memset(&temp, 0, sizeof(temp));
	if (getMinConsecutivePairs(ctx->player->cardIdPlan, ctx->player->cardFaceStat, &temp, 3) == 1) {
		memcpy(backupCardIdPlan, ctx->player->cardIdPlan, sizeof(backupCardIdPlan));
		memcpy(backupCardFaceStat, ctx->player->cardFaceStat, sizeof(backupCardFaceStat));
		
		deepCopyComb(&ctx->tempCombArray[ctx->tempCombNum], &temp);
		ctx->tempCombNum++;
		backtrack(ctx);
		ctx->tempCombNum--;
		destroyOneComb(&ctx->tempCombArray[ctx->tempCombNum]);
		memset(&ctx->tempCombArray[ctx->tempCombNum], 0, sizeof(Comb));
		
		memcpy(ctx->player->cardIdPlan, backupCardIdPlan, sizeof(backupCardIdPlan));
		memcpy(ctx->player->cardFaceStat, backupCardFaceStat, sizeof(backupCardFaceStat));
		destroyOneComb(&temp);
	}
	
	// 4.7 三张（单次尝试）
	memset(&temp, 0, sizeof(temp));
	if (getMinGroup(ctx->player->cardIdPlan, ctx->player->cardFaceStat, &temp, 3) == 1) {
		memcpy(backupCardIdPlan, ctx->player->cardIdPlan, sizeof(backupCardIdPlan));
		memcpy(backupCardFaceStat, ctx->player->cardFaceStat, sizeof(backupCardFaceStat));
		
		deepCopyComb(&ctx->tempCombArray[ctx->tempCombNum], &temp);
		ctx->tempCombNum++;
		backtrack(ctx);
		ctx->tempCombNum--;
		destroyOneComb(&ctx->tempCombArray[ctx->tempCombNum]);
		memset(&ctx->tempCombArray[ctx->tempCombNum], 0, sizeof(Comb));
		
		memcpy(ctx->player->cardIdPlan, backupCardIdPlan, sizeof(backupCardIdPlan));
		memcpy(ctx->player->cardFaceStat, backupCardFaceStat, sizeof(backupCardFaceStat));
		destroyOneComb(&temp);
	}
	
	// 4.8 对子（单次尝试）
	memset(&temp, 0, sizeof(temp));
	if (getMinGroup(ctx->player->cardIdPlan, ctx->player->cardFaceStat, &temp, 2) == 1) {
		memcpy(backupCardIdPlan, ctx->player->cardIdPlan, sizeof(backupCardIdPlan));
		memcpy(backupCardFaceStat, ctx->player->cardFaceStat, sizeof(backupCardFaceStat));
		
		deepCopyComb(&ctx->tempCombArray[ctx->tempCombNum], &temp);
		ctx->tempCombNum++; 
		backtrack(ctx);
		ctx->tempCombNum--;
		destroyOneComb(&ctx->tempCombArray[ctx->tempCombNum]);
		memset(&ctx->tempCombArray[ctx->tempCombNum], 0, sizeof(Comb));
		
		memcpy(ctx->player->cardIdPlan, backupCardIdPlan, sizeof(backupCardIdPlan));
		memcpy(ctx->player->cardFaceStat, backupCardFaceStat, sizeof(backupCardFaceStat));
		destroyOneComb(&temp);
	}
	
	// 4.9 单张（最后尝试，仅当无其他组合时）
	memset(&temp, 0, sizeof(temp));
	if (getMinGroup(ctx->player->cardIdPlan, ctx->player->cardFaceStat, &temp, 1) == 1) {
		memcpy(backupCardIdPlan, ctx->player->cardIdPlan, sizeof(backupCardIdPlan));
		memcpy(backupCardFaceStat, ctx->player->cardFaceStat, sizeof(backupCardFaceStat));
		
		deepCopyComb(&ctx->tempCombArray[ctx->tempCombNum], &temp);
		ctx->tempCombNum++;
		backtrack(ctx);
		ctx->tempCombNum--;
		destroyOneComb(&ctx->tempCombArray[ctx->tempCombNum]);
		memset(&ctx->tempCombArray[ctx->tempCombNum], 0, sizeof(Comb));
		
		memcpy(ctx->player->cardIdPlan, backupCardIdPlan, sizeof(backupCardIdPlan));
		memcpy(ctx->player->cardFaceStat, backupCardFaceStat, sizeof(backupCardFaceStat));
		destroyOneComb(&temp);
	}
}

void planCombs_strategy2(Player* ptrPlayer) {
	// 1. 初始化牌组：复制持牌到规划用牌组
	cloneCards(ptrPlayer->cardIdPlay, ptrPlayer->cardIdPlan);
	
	// 2. 计算玩家总牌数
	int totalCards = ptrPlayer->cardNum;
	
	// 3. 初始化回溯上下文
	BacktrackContext ctx = {0};
	ctx.player = ptrPlayer;
	ctx.totalCards = totalCards;
	ctx.bestSingleCount = INT_MAX; // 初始最优单张数为最大值
	ctx.bestCombNum = ARRAY_COMB_SIZE;
	ctx.tempCombNum = 0; // 初始无临时组合
	memset(ctx.bestCombArray, 0, sizeof(ctx.bestCombArray));
	memset(ctx.tempCombArray, 0, sizeof(ctx.tempCombArray));
	
	// 4. 启动递归回溯：枚举所有组合可能
	backtrack(&ctx);
	
	// 5. 释放玩家原有组合的内存
	destroyPlayerComb(ctx.player);
	
	// 6. 复制最优组合到玩家（深拷贝）
	ptrPlayer->combNum = ctx.bestCombNum;
	for (int i = 0; i < ctx.bestCombNum; i++) {
		deepCopyComb(&ptrPlayer->combArray[i], &ctx.bestCombArray[i]);
	}
	
	// 7. 释放回溯上下文的内存
	destroyBestCombArray(&ctx);
}


// 为每个玩家找到组合
void planGame_strategy2( Player playerArray[] ) {
	planCombs_strategy2(&playerArray[0]);
	for (int i = 1 ;i < PLAYER_NUM ;i++) {
		planCombs_basic(&playerArray[i]);
	}
}

// 拆顺子并打出后后更新手牌
void updatePlayer_strategy2( Player* ptrPlayer ) {
	// 置零玩家组合
	destroyPlayerComb(ptrPlayer);
	
	cloneCards(ptrPlayer->cardIdPlay, ptrPlayer->cardIdPlan);   // 操作plan数组
	ptrPlayer->faceNum = countCards(ptrPlayer->cardIdPlan, ptrPlayer->cardFaceStat);
	if (ptrPlayer->playerName == 'A') {
		planCombs_strategy2(ptrPlayer);
	} else {
		planCombs_basic(ptrPlayer);
	}
}

// 进行对战	
void playGame_strategy2( Player playerArray[], int firstPlayer) {
	int combSeq;
	int needUpdate;
	int isWin = 0;
	int playerIndex = firstPlayer;
	char currPlayer = '\0';
	Player *ptrCurrPlayer;
	Comb currComb;
	memset(&currComb, 0, sizeof(Comb)); 
	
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
				updatePlayer_strategy2(ptrCurrPlayer);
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
int runSingleGame_strategy2(int gameIdx, bool useSavedDeck, const char* deckFile) {
	Player playerArray[PLAYER_NUM];			// 初始化
	initializeGame(playerArray);
	
	int allCards[CARD_ALL_NUM] = {0};
	prepareGame(allCards, playerArray, useSavedDeck, deckFile, gameIdx);
	
	printf("\nGame %d\n", gameIdx + 1);
	
	printf("\nDraw results:\n");
	displayGame( playerArray, DISPLAY_CARDPLAY );
	printf("\nCount results:\n");
	displayGame( playerArray, DISPLAY_FACESTAT );
	
	planGame_strategy2(playerArray);
	
	printf("\nPlan results:\n");
	displayGame( playerArray, DISPLAY_COMBLIST);
	
	printf("\nPlay Game:\n");
	playGame_strategy2(playerArray,gameIdx % PLAYER_NUM);
	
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

