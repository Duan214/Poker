#include "poker.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

// 保存1000局发牌结果到文件（每行：玩家1手牌 + 玩家2手牌 + ...）
void saveDecksToFile(const char* filename, int totalRuns) {
	FILE* fp = fopen(filename, "w");
	if (!fp) {
		perror("Failed to create deck file");
		exit(1);
	}
	
	srand(time(NULL)); 
	
	int allCards[CARD_ALL_NUM];
	Player tempPlayers[PLAYER_NUM];
	for (int run = 0; run < totalRuns; run++) {
		// 初始化每局的牌标记数组
		memset(allCards, 0, sizeof(int) * CARD_ALL_NUM);
		// 初始化临时玩家（仅用于保存手牌）
		for (int i = 0; i < PLAYER_NUM; i++) {
			memset(&tempPlayers[i], 0, sizeof(Player));
		}
		
		// 执行原逻辑发牌（和比赛时的发牌逻辑完全一致）
		for (int i = 0; i < PLAYER_NUM; i++) {
			drawCards(allCards, tempPlayers[i].cardIdPlay);
			sortCards(tempPlayers[i].cardIdPlay); // 排序后保存，和比赛一致
		}
		
		// 保存当前局所有玩家的手牌（格式：玩家1的PLAYER_CARD_NUM张牌 + 玩家2的 + ...）
		for (int i = 0; i < PLAYER_NUM; i++) {
			for (int j = 0; j < PLAYER_CARD_NUM; j++) {
				fprintf(fp, "%d ", tempPlayers[i].cardIdPlay[j]);
			}
		}
		fprintf(fp, "\n");
	}
	fclose(fp);
}

// 从文件加载指定局的发牌结果到playerArray
void loadDeckFromFile(const char* filename, int run, Player playerArray[]) {
	FILE* fp = fopen(filename, "r");
	if (!fp) {
		perror("Failed to open deck file");
		exit(1);
	}
	
	char line[4096]; // 足够容纳所有玩家的手牌
	int lineCount = 0;
	// 定位到指定局的行
	while (fgets(line, sizeof(line), fp) != NULL) {
		if (lineCount == run) {
			break;
		}
		lineCount++;
	}
	if (lineCount != run) {
		fprintf(stderr, "第%d局发牌结果不存在！\n", run);
		fclose(fp);
		exit(1);
	}
	fclose(fp);
	
	// 解析该行数据到每个玩家的手牌
	char* token = strtok(line, " ");
	for (int i = 0; i < PLAYER_NUM; i++) {
		for (int j = 0; j < PLAYER_CARD_NUM; j++) {
			if (!token) {
				fprintf(stderr, "发牌结果格式错误！\n");
				exit(1);
			}
			playerArray[i].cardIdPlay[j] = atoi(token);
			token = strtok(NULL, " ");
		}
		// 加载后仍需排序（和原逻辑一致）+ 统计牌面
		sortCards(playerArray[i].cardIdPlay);
		playerArray[i].faceNum = countCards(playerArray[i].cardIdPlay, playerArray[i].cardFaceStat);
	}
}

// 新增参数：useSavedDeck（是否加载保存的发牌结果）、deckFile（文件路径）、run（第几局）
void prepareGame( int allCards[], Player playerArray[], bool useSavedDeck, const char* deckFile, int run ) {
	if (useSavedDeck) {
		// 加载模式：跳过drawCards，直接用保存的手牌
		loadDeckFromFile(deckFile, run, playerArray);
		// 初始化allCards（虽然加载模式用不到，但避免野值）
		memset(allCards, 0, sizeof(int) * CARD_ALL_NUM);
	} else {
		// 原随机发牌模式
		memset(allCards, 0, sizeof(int) * CARD_ALL_NUM); // 显式初始化标记数组（补全原隐含逻辑）
		for (int i = 0 ;i < PLAYER_NUM ;i++) {
			drawCards(allCards, playerArray[i].cardIdPlay);
			sortCards(playerArray[i].cardIdPlay);
			playerArray[i].faceNum = countCards(playerArray[i].cardIdPlay, playerArray[i].cardFaceStat);
		}
	}
}





