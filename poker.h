// poker.h
#ifndef POKER_H
#define POKER_H

#include <stdbool.h>
// Constants used for this program
// **********************************
// Constant for the games
#define TOTAL_RUNS 1000
#define DECK_FILE "poker_decks.txt"  // 保存发牌结果的文件

// Constant for the cards
#define ONE_PAIR_CARD_NUM  52
#define PAIR_NUM 		   2 
#define CARD_ALL_NUM 	   (ONE_PAIR_CARD_NUM * PAIR_NUM)
#define CARD_FACE_RANGE    13
#define CARD_SUIT_RANGE    4

// Constants for the game and players
// constraints: PLAYER_CARD_NUM * PLAYER_NUM <= CARD_ALL_NUM
#define PLAYER_NUM         4
#define PLAYER_CARD_NUM    13

// Constant for array index in cardFaceStat[CARD_FACE_RANGE][3]
#define FACESTAT_FACE      0		// 牌面
#define FACESTAT_SEQ1      1		// 起始序号
#define FACESTAT_COUNT     2		// 张数

// Constant for the array size
#define ARRAY_SEQ_SIZE     26
#define ARRAY_COMB_SIZE    26

// Constant for combinations
#define COMB_TYPE_NUM      10
#define COMB_SERIES_MIN_LENGTH  5	// 顺子的长度范围
#define COMB_SERIES_MAX_LENGTH  10  // should be smaller than PLAYER_CARD_NUM
#define COMB_BOMB_MIN_SIZE 4	

// Constant for display
#define DISPLAY_CARDPLAY   0
#define DISPLAY_FACESTAT   1
#define DISPLAY_COMBLIST   2


// Constants to display card information
extern const char faceStr[][3];
extern const char suitStr[][2];

// **************************************************
// Data types used for this program
// **************************************************
//
// struct CombinationCards describe a group of cards
typedef struct {
    int typeId;		// 组合种类
    int *seqArray;	// 存放组合ID的数组
    int seqNum;		// 组合中牌的数量
    int maxFace;	// 组合中的最大牌面
} Comb;

//
// Struct Player describe the cards in a player's hand
typedef struct
{
    char playerName;
    int  cardIdPlay[PLAYER_CARD_NUM];
    int  cardIdPlan[PLAYER_CARD_NUM];
    int  cardNum;
    int  cardFaceStat[CARD_FACE_RANGE][3];
    int  faceNum;
    Comb combArray[ARRAY_COMB_SIZE];
    int  combNum;
} Player;

// 回溯上下文：封装所有需要共享的状态（替代嵌套函数的外层变量）
typedef struct {
	Player* player;          // 玩家指针（核心）
	int totalCards;           // 玩家总牌数
	// 最优解相关
	int bestSingleCount;     // 最优单张数量（初始为PLATER_CARD_NUM）
	Comb bestCombArray[ARRAY_COMB_SIZE]; // 最优组合集合
	int bestCombNum;         // 最优组合数量
	// 临时状态（当前探索路径）
	Comb tempCombArray[ARRAY_COMB_SIZE]; // 当前尝试的组合
	int tempCombNum;         // 当前组合数量
	// 回溯用临时缓存（保存牌组状态）
	int tempCardIdPlan[PLAYER_CARD_NUM];    // 临时牌ID数组
	int tempCardFaceStat[CARD_FACE_RANGE][3]; // 临时牌面统计
} BacktrackContext;

enum COMBTYPE {
	TYPE_NULL = 0,          // 无效组合
	TYPE_SINGLE,            // 1: 单张
	TYPE_PAIR,              // 2: 对子
	TYPE_TRIPLET,           // 3: 三张
	TYPE_CONSECUTIVE_PAIRS, // 4: 连对（如334455，至少3对）
	TYPE_TRIPLET_ONE,       // 5: 三带一（3+1）
	TYPE_TRIPLET_TWO,       // 6: 三带二（3+2）
	TYPE_SERIES,            // 7: 顺子
	TYPE_PLANE,             // 8: 飞机（如333444，至少2组3张）
	TYPE_BOMB               // 9: 炸弹（>=4张，牌数越多优先级越高）
};

// **********************************
// Functions used for this program
// **********************************

// Micro function for card calculation
int getCardFaceById(int x);		// ID->牌面
int getCardSuitById(int x);		// ID->花色

// File: card.c
// Functions related to cards
void drawCards( int allCards[], int onePlayerCards[] );			// 发牌
void sortCards( int onePlayerCards[] );							// 按ID%54把牌按顺序排好
void cloneCards(int cardsSrc[], int cardsDst[]);				// 复制手牌
int countCards( int onePlayerCards[], int cardFaceStat[][3] );	// 清点手牌，存入数组中
void displayOneCard( int cardId );								// 按牌面和花色展示一张牌


// File: comb.c
// Function related to card combinations
int getMinGroup ( int onePlayerCards[], int cardFaceStat[][3], Comb *foundComb, int groupSize );		//单张，对子，三张
int getMinSeries( int onePlayerCards[], int cardFaceStat[][3], Comb *foundComb, int seriesSize );		//顺子
int getMinConsecutivePairs(int onePlayerCards[], int cardFaceStat[][3], Comb *foundComb, int pairCount);//连对
int getMinTripletOne(int onePlayerCards[], int cardFaceStat[][3], Comb *foundComb);						//3 + 1
int getMinTripletTwo(int onePlayerCards[], int cardFaceStat[][3], Comb *foundComb);						// 3 + 2
int getMinPlane(int onePlayerCards[], int cardFaceStat[][3], Comb *foundComb, int groupCount);			//飞机
void cloneOneComb( Comb *combSrc, Comb *combDst );														// 克隆组合
void displayOneComb( int playerCards[], const Comb* oneComb );														// 展示组合
void destroyOneComb( Comb* currComb );																	// 释放组合内存（初始化）


// File: player.c
// Functions related to one player
void initializePlayer(Player* ptrPlayer, char playerName );						// 初始player组合体，命名，其他元素置零
int getNextComb( Player* ptrPlayer );											// 第一个出牌时，看看有无组合可出
int getBiggerComb( Player* ptrPlayer, Comb* ptrTargetComb, int *needUpdate );	// 跟牌时，看有无更大的组合
void planCombs_basic( Player* ptrPlayer );										// 基本的出牌策略
void playOneComb( Player* ptrPlayer, int comSeq );								// 打出组合后的数据更新
void destroyPlayerComb( Player* ptrPlayer );									// 释放玩家所有组合的内存
void displayPlayerCards( Player* ptrPlayer );									// 展示手牌
void displayPlayerStat( Player* ptrPlayer );									// 展示牌面统计信息
void displayPlayerPlan( Player* ptrPlayer );									// 展示按计划组合好的牌
void displayPlayerPlay( Player* ptrPlayer, int combSeq );						// 玩家进行跟牌或放弃

// File: strategy1.c
// Functions related to basic card-playing strategy
void planGame_strategy1( Player playerArray[] );								// 策略一的组合方式：所有人相同
void updatePlayer_strategy1( Player* ptrPlayer );								// 拆顺子并打出后后更新手牌（因为涉及到不同plangame函数，把update也进行区分）
void playGame_strategy1( Player playerArray[], int firstPlayer);				// 进行对战（因为涉及不同update，把playgame进行区分）
int runSingleGame_strategy1(int gameIdx, bool useSavedDeck, const char* deckFile);// 进行单局游戏，包括发牌，组合，出牌，按gameIdx每回合先出牌的玩家不同

// File: strategy2.c
// Functions related to basic card-playing strategy
void planCombs_strategy2( Player* ptrPlayer );									// 策略二：A的组合方式为单张最少，其他人不变
void planGame_strategy2( Player playerArray[] );
void updatePlayer_strategy2( Player* ptrPlayer );
void playGame_strategy2( Player playerArray[], int firstPlayer);
int runSingleGame_strategy2(int gameIdx, bool useSavedDeck, const char* deckFile);

// File: strategy3.c
// Functions related to basic card-playing strategy
int getMinComb(Player* ptrPlayer);
int getCombTypePriority(int typeId);											// 按类型序号找到最小的牌
int getBiggerComb_strategy3(Player* ptrPlayer, Comb* ptrTargetComb, int* needUpdate, Player playerArray[]);
int getNextComb_strategy3(Player* ptrPlayer, Player playerArray[]);
void planGame_strategy3( Player playerArray[] );								// 同策略一，使用基础方式组合
void updatePlayer_strategy3( Player* ptrPlayer );
void playGame_strategy3( Player playerArray[], int firstPlayer);
int runSingleGame_strategy3(int gameIdx, bool useSavedDeck, const char* deckFile);

// File: game.c
// Functions related to multiple players, or the whole game
void initializeGame( Player playerArray[] );									// 初始化playerArray[]数组
void reportGame( Player playerArray[] );										// 展示胜者，其他人剩余牌数
void displayGame( Player playerArray[], int displayMode );						// 展示不同玩家的手牌/ 分类后/ 组合后

// File: drawcardstoFile.c
// Functions to draw cards & read cards to ensure the two strategies have same cards
void prepareGame( int allCards[], Player playerArray[], bool useSavedDeck, const char* deckFile, int run );
void saveDecksToFile(const char* filename, int totalRuns);
void loadDeckFromFile(const char* filename, int run, Player playerArray[]);

#endif // POKER_H
