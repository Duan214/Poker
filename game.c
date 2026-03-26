#include "poker.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


// Functions related to multiple players, or the whole game
// 初始化数组中的每一个数组
void initializeGame( Player playerArray[] ) {
	for (int i = 0 ;i < PLAYER_NUM ;i++) {
		char playerName = 'A' + i;
		initializePlayer(&playerArray[i], playerName);
	}
}

// 展示胜者，其他人剩的牌数
void reportGame( Player playerArray[] ) {
	int remainCards;
	for (int i = 0 ;i < PLAYER_NUM ;i++) {
		remainCards = playerArray[i].cardNum;
		if (remainCards == 0) {
			printf("  Player_%c is the winner!\n", playerArray[i].playerName);
		} else {
			printf("  Player_%c remains %d cards.\n", playerArray[i].playerName,remainCards);
		}
	}
}

// 展示不同玩家的手牌/ 分类后/ 组合后
void displayGame( Player playerArray[], int displayMode ) {
	for (int i = 0 ;i < PLAYER_NUM ;i++) {
		switch (displayMode) {
			case DISPLAY_CARDPLAY:
				displayPlayerCards(&playerArray[i]);
				break;
			case DISPLAY_FACESTAT:
				displayPlayerStat(&playerArray[i]);
				break;
			case DISPLAY_COMBLIST:
				displayPlayerPlan(&playerArray[i]);
				break;
			default :
				break;
		}
 	}
}
