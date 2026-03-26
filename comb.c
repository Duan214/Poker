#include "poker.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


// Function related to card combinations
// 用于查找最小值组合（Comb）的函数，找同类型的牌，返回1说明找到了
int getMinGroup ( int onePlayerCards[], int cardFaceStat[][3], Comb *foundComb, int groupSize ) {
	// 初始化组合为无效
	foundComb->typeId = TYPE_NULL;    // TYPE_NULL:枚举类型中 0
    foundComb->seqNum = 0;
    foundComb->maxFace = -1;
    foundComb->seqArray = NULL;

    int minFace = CARD_FACE_RANGE;  // 初始为最大牌面13
    int index = -1;
    int face,count;
    for (int i = 0; i < CARD_FACE_RANGE; i++) {
	    face = cardFaceStat[i][FACESTAT_FACE];      // 牌面
        count = cardFaceStat[i][FACESTAT_COUNT];    // 张数
        if (face != -1 && count >= groupSize && face <= minFace) {
            minFace = face;
            index = i;
        }
    }

    if (index == -1) {
    	return 0;
	}
	
	foundComb->seqArray = (int*)malloc(groupSize * sizeof(int));
    if (foundComb->seqArray == NULL) {
        perror("failed in getMinGroup"); 
        foundComb->seqNum = 0;
        foundComb->maxFace = -1;
        foundComb->seqArray = NULL;
        return 0;
    }

    switch (groupSize) {
        case 1: foundComb->typeId = TYPE_SINGLE;     break;
		case 2: foundComb->typeId = TYPE_PAIR;       break;
		case 3: foundComb->typeId = TYPE_TRIPLET;    break;
		default: 		// 炸弹：groupSize>=4
		if (groupSize >= COMB_BOMB_MIN_SIZE) {
			foundComb->typeId = TYPE_BOMB;
		} else {
			return 0; // 无效组大小
		}
		break;
		
    }

    foundComb->maxFace = minFace;                	// 同类型牌面，最大牌面就是本身
    foundComb->seqNum = groupSize;               	// 组合有效牌数

    for (int i = 0; i < groupSize; i++) {			// 序号数组，一类牌groupsize张
        foundComb->seqArray[i] = cardFaceStat[index][FACESTAT_SEQ1] + i;
    }

	// 更新数组状态
    cardFaceStat[index][FACESTAT_COUNT] -= groupSize;  //牌数减去用过的
    if (cardFaceStat[index][FACESTAT_COUNT] > 0) {
        cardFaceStat[index][FACESTAT_SEQ1]++;  // 原来的牌序号向后移位
    } else {
	   	cardFaceStat[index][FACESTAT_FACE] = -1;
	}

    return 1;
}

// 用于查找最小值序列的函数，找到顺子，思路同上
int getMinSeries( int onePlayerCards[], int cardFaceStat[][3], Comb *foundComb, int seriesSize ) {
	// 初始化组合为无效
	foundComb->typeId = TYPE_NULL;    // TYPE_NULL:枚举类型中 0
    foundComb->seqNum = 0;
    foundComb->maxFace = -1;
    foundComb->seqArray = NULL;

    int minFace = CARD_FACE_RANGE;  // 初始为最大牌面13
    int index = -1;
    int face, count, start_face;
    int isFound;           //是否找到顺子

    for (int i = 0; i <= CARD_FACE_RANGE - seriesSize; i++) {    // i是起始索引，j是后面连着的几张
    	isFound = 1;
    	start_face = cardFaceStat[i][FACESTAT_FACE];
    	for (int j = 0 ;j < seriesSize ;j++) {
    		face = cardFaceStat[i + j][FACESTAT_FACE];      // 牌面
        	count = cardFaceStat[i + j][FACESTAT_COUNT];    // 张数
        	if (face == -1 || count == 0 || face != start_face + j) {  // 判断是否连续
        		isFound = 0;
            	break;
        	}
		}

		if (isFound == 1) {
			minFace = start_face;
            index = i;
            break;          // 直接break确保找到的是最小的顺子（i从大到小遍历也可，但费劲）
		}
    }

    if (index == -1) {
    	return 0;
	}
	
	// 分配内存
	foundComb->seqArray = (int*)malloc(seriesSize * sizeof(int));
    if (foundComb->seqArray == NULL) {
        perror("failed in getMinSeries");
        foundComb->seqNum = 0;
        foundComb->maxFace = -1;
        foundComb->seqArray == NULL;
        return 0;
    }

	
	// 填充组合信息
	foundComb->typeId = TYPE_SERIES;             	// 6：顺子
    foundComb->maxFace = minFace + seriesSize - 1;  // 顺子的头加长度
    foundComb->seqNum = seriesSize;               	// 组合有效牌数

    for (int i = 0; i < seriesSize; i++) {          // 序号数组，每类牌一张
        foundComb->seqArray[i] = cardFaceStat[index + i][FACESTAT_SEQ1];
    }

	// 更新数组状态，注意同数字牌的花色
	for (int i = 0 ;i < seriesSize ;i++) {
		cardFaceStat[index + i][FACESTAT_COUNT]--;

		if (cardFaceStat[index + i][FACESTAT_COUNT] > 0) {
        	cardFaceStat[index + i][FACESTAT_SEQ1]++;  // 原来的牌序号向后移位
    	} else {
    		cardFaceStat[index + i][FACESTAT_FACE] = -1;
		}
	}

    return 1;
}

// 找到最小的连对（连续三个对子），思路依旧同上(这里引入pairCount方便后续修改连对的数量限制)
int getMinConsecutivePairs(int onePlayerCards[], int cardFaceStat[][3], Comb *foundComb, int pairCount) {
	// 初始化组合为无效
	foundComb->typeId = TYPE_NULL;
	foundComb->seqNum = 0;
	foundComb->maxFace = -1;
	foundComb->seqArray = NULL;
	
	// 连对有3对
	if (pairCount < 3) {
		return 0;
	}
	
	int minFace = CARD_FACE_RANGE; // 初始为最大牌面（13）
	int index = -1; // 连续对子的起始索引
	int face, count, start_face;// 当前牌面，每个牌面的牌数，开始的牌面
	int isFound;
	
	// 遍历找连续的pairCount个对子
	for (int i = 0; i <= CARD_FACE_RANGE - pairCount; i++) {
		isFound = 1;
		start_face = cardFaceStat[i][FACESTAT_FACE];
		
		// 检查当前位置及后续pairCount个牌面是否都是对子
		for (int j = 0; j < pairCount; j++) {
			face = cardFaceStat[i + j][FACESTAT_FACE];
			count = cardFaceStat[i + j][FACESTAT_COUNT];
			// 条件：牌面有效、至少2张、牌面连续
			if (face == -1 || count < 2 || face != start_face + j) {
				isFound = 0;
				break;
			}
		}
		
		// 更新最小起始牌面
		if (isFound == 1 && start_face < minFace) {
			minFace = start_face;
			index = i;
		}
	}
	
	// 未找到有效连对
	if (index == -1) {
		return 0;
	}
	
	// 分配内存
	int totalSize = 2 * pairCount;
	foundComb->seqArray = (int*)malloc(totalSize * sizeof(int));
	if (foundComb->seqArray == NULL) {
		perror("failed in getMinConsecutivePairs");
		foundComb->seqNum = 0;
		foundComb->maxFace = -1;
		foundComb->seqArray == NULL;
		return 0;
	}
	
	// 填充组合信息
	foundComb->typeId = TYPE_CONSECUTIVE_PAIRS;
	foundComb->seqNum = totalSize;
	foundComb->maxFace = minFace + pairCount - 1; // 最大牌面（最后一个对子）
	
	// 填充序号数组：每个对子取2个连续序号
	int seqIdx = 0;
	int currSeq;
	for (int i = 0; i < pairCount; i++) {
		currSeq = cardFaceStat[index + i][FACESTAT_SEQ1];
		foundComb->seqArray[seqIdx++] = currSeq;
		foundComb->seqArray[seqIdx++] = currSeq + 1;
	}
	
	// 更新牌面统计：每个对子减少2张，序号后移（不会重复使用已经被当前组合占用的牌）
	for (int i = 0; i < pairCount; i++) {
		cardFaceStat[index + i][FACESTAT_COUNT] -= 2;
		if (cardFaceStat[index + i][FACESTAT_COUNT] > 0) {
			cardFaceStat[index + i][FACESTAT_SEQ1] += 2;
		} else {
			cardFaceStat[index + i][FACESTAT_FACE] = -1; // 牌面无效
		}
	}
	
	return 1;
}

// 找到最小三带一
int getMinTripletOne(int onePlayerCards[], int cardFaceStat[][3], Comb *foundComb) {
	// 初始化组合为无效
	foundComb->typeId = TYPE_NULL;
	foundComb->seqNum = 0;
	foundComb->maxFace = -1;
	foundComb->seqArray = NULL;
	
	// 找最小的3张的牌面
	int tripletIndex = -1;
	int minTripletFace = CARD_FACE_RANGE;	// 初始为最大牌面13
	int face, count;
	for (int i = 0; i < CARD_FACE_RANGE; i++) {
		face = cardFaceStat[i][FACESTAT_FACE];
		count = cardFaceStat[i][FACESTAT_COUNT];
		if (face != -1 && count >= 3 && face < minTripletFace) {
			minTripletFace = face;
			tripletIndex = i;
		}
	}
	if (tripletIndex == -1) { // 无3张牌面，无法组成三带一
		return 0;
	}
	
	// 找最小的1张单张(直接找单张，不拆牌)
	int singleIndex = -1;
	int minSingleFace = CARD_FACE_RANGE;	// // 初始为最大牌面13
	for (int i = 0; i < CARD_FACE_RANGE; i++) {
		face = cardFaceStat[i][FACESTAT_FACE];
		count = cardFaceStat[i][FACESTAT_COUNT];
		if (face == -1 || count < 1) {
			continue;
		}
		
		if (face < minSingleFace && count == 1) {
			minSingleFace = face;
			singleIndex = i;
		}
	}
	if (singleIndex == -1) { // 无可用单张，无法组成三带一
		return 0;
	}
	
	// 分配内存
	foundComb->seqArray = (int*)malloc(4 * sizeof(int));
	if (foundComb->seqArray == NULL) {
		perror("failed in getMinTripletOne");
		foundComb->seqNum = 0;
		foundComb->maxFace = -1;
		foundComb->seqArray == NULL;
		return 0;
	}
	
	// 填充组合信息（最大牌面按3张的算）
	foundComb->typeId = TYPE_TRIPLET_ONE;	// 4: 三带一
	foundComb->seqNum = 4;
	foundComb->maxFace = minTripletFace;
	
	int tripletSeq = cardFaceStat[tripletIndex][FACESTAT_SEQ1];
	foundComb->seqArray[0] = tripletSeq;
	foundComb->seqArray[1] = tripletSeq + 1;
	foundComb->seqArray[2] = tripletSeq + 2;
	foundComb->seqArray[3] = cardFaceStat[singleIndex][FACESTAT_SEQ1];
	
	// 更新数组状态
	cardFaceStat[tripletIndex][FACESTAT_COUNT] -= 3;		// 3张牌面减少3张
	if (cardFaceStat[tripletIndex][FACESTAT_COUNT] > 0) {
		cardFaceStat[tripletIndex][FACESTAT_SEQ1] += 3;
	} else {
		cardFaceStat[tripletIndex][FACESTAT_FACE] = -1;
	}

	cardFaceStat[singleIndex][FACESTAT_COUNT] -= 1;			// 1张牌面减少1张
	if (cardFaceStat[singleIndex][FACESTAT_COUNT] > 0) {
		cardFaceStat[singleIndex][FACESTAT_SEQ1] += 1;
	} else {
		cardFaceStat[singleIndex][FACESTAT_FACE] = -1;
	}
	
	return 1;
}

// 找到最小三带二，思路同上
int getMinTripletTwo(int onePlayerCards[], int cardFaceStat[][3], Comb *foundComb) {
	// 初始化组合为无效
	foundComb->typeId = TYPE_NULL;
	foundComb->seqNum = 0;
	foundComb->maxFace = -1;
	foundComb->seqArray = NULL;
	
	// 找最小的3张的牌面
	int tripletIndex = -1;
	int minTripletFace = CARD_FACE_RANGE;	// 初始为最大牌面13
	int face, count;
	for (int i = 0; i < CARD_FACE_RANGE; i++) {
		face = cardFaceStat[i][FACESTAT_FACE];
		count = cardFaceStat[i][FACESTAT_COUNT];
		if (face != -1 && count >= 3 && face < minTripletFace) {
			minTripletFace = face;
			tripletIndex = i;
		}
	}
	if (tripletIndex == -1) { // 无3张牌面，无法组成三带一
		return 0;
	}
	
	// 找最小的对子（不拆牌）
	int pairIndex = -1;
	int minPairFace = CARD_FACE_RANGE;
	for (int i = 0; i < CARD_FACE_RANGE; i++) {
		int face = cardFaceStat[i][FACESTAT_FACE];
		int count = cardFaceStat[i][FACESTAT_COUNT];
		if (face == -1 || count < 2) {
			continue;
		}
		
		if (face < minPairFace && count == 2) {
			minPairFace = face;
			pairIndex = i;
		}
	}
	if (pairIndex == -1) {
		return 0;
	}
	
	// 分配内存
	foundComb->seqArray = (int*)malloc(5 * sizeof(int));
	if (foundComb->seqArray == NULL) {
		perror("failed in getMinTripletTwo");
		foundComb->seqNum = 0;
		foundComb->maxFace = -1;
		foundComb->seqArray == NULL;
		return 0;
	}
	
	// 填充组合信息（最大牌面按3张的算）
	foundComb->typeId = TYPE_TRIPLET_TWO;	// 5: 三带二
	foundComb->seqNum = 5;
	foundComb->maxFace = minTripletFace;
	
	int tripletSeq = cardFaceStat[tripletIndex][FACESTAT_SEQ1];
	foundComb->seqArray[0] = tripletSeq;
	foundComb->seqArray[1] = tripletSeq + 1;
	foundComb->seqArray[2] = tripletSeq + 2;
	int pairSeq = cardFaceStat[pairIndex][FACESTAT_SEQ1];
	foundComb->seqArray[3] = pairSeq;
	foundComb->seqArray[4] = pairSeq + 1;
	
	// 更新牌面统计
	cardFaceStat[tripletIndex][FACESTAT_COUNT] -= 3;	// 3张牌面减少3张
	if (cardFaceStat[tripletIndex][FACESTAT_COUNT] > 0) {
		cardFaceStat[tripletIndex][FACESTAT_SEQ1] += 3;
	} else {
		cardFaceStat[tripletIndex][FACESTAT_FACE] = -1;
	}
	
	cardFaceStat[pairIndex][FACESTAT_COUNT] -= 2;	// 2张对子减少2张
	if (cardFaceStat[pairIndex][FACESTAT_COUNT] > 0) {
		cardFaceStat[pairIndex][FACESTAT_SEQ1] += 2;
	} else {
		cardFaceStat[pairIndex][FACESTAT_FACE] = -1;
	}
	
	return 1;
}

// 找到最小飞机（连续的三张，目前不支持带翅膀）((这里引入pairCount方便后续修改飞机中三张的数量限制))
int getMinPlane(int onePlayerCards[], int cardFaceStat[][3], Comb *foundComb, int groupCount) {
	// 初始化组合为无效
	foundComb->typeId = TYPE_NULL;
	foundComb->seqNum = 0;
	foundComb->maxFace = -1;
	foundComb->seqArray = NULL;
	
	// 飞机为2组3张
	if (groupCount < 2) {
		return 0;
	}
	
	int minFace = CARD_FACE_RANGE; // 初始为最大牌面（13）
	int index = -1; // 连续三张的起始索引
	int face, count, start_face;// 当前牌面，每个牌面的牌数，开始的牌面
	int isFound;
	
	// 遍历找连续的groupCount组3张
	for (int i = 0; i <= CARD_FACE_RANGE - groupCount; i++) {
		isFound = 1;
		start_face = cardFaceStat[i][FACESTAT_FACE];
		
		// 检查当前位置及后续groupCount个牌面是否都是3张
		for (int j = 0; j < groupCount; j++) {
			face = cardFaceStat[i + j][FACESTAT_FACE];
			count = cardFaceStat[i + j][FACESTAT_COUNT];
			// 条件：牌面有效、至少3张、牌面连续
			if (face == -1 || count < 3 || face != start_face + j) {
				isFound = 0;
				break;
			}
		}
		
		// 更新最小起始牌面
		if (isFound == 1 && start_face < minFace) {
			minFace = start_face;
			index = i;
		}
	}
	
	// 未找到有效飞机
	if (index == -1) {
		return 0;
	}
	
	// 分配内存
	int totalSize = 3 * groupCount;
	foundComb->seqArray = (int*)malloc(totalSize * sizeof(int));
	if (foundComb->seqArray == NULL) {
		perror("failed in getMinPlane");
		foundComb->seqNum = 0;
		foundComb->maxFace = -1;
		foundComb->seqArray == NULL;
		return 0;
	}
	
	// 填充组合信息
	foundComb->typeId = TYPE_PLANE;		// 8: 飞机
	foundComb->seqNum = totalSize;
	foundComb->maxFace = minFace + groupCount - 1; // 飞机最大牌面（最后一组3张）
	
	// 填充序号数组：每组3张取连续序号
	int seqIdx = 0;
	int currSeq; 
	for (int i = 0; i < groupCount; i++) {
		currSeq = cardFaceStat[index + i][FACESTAT_SEQ1];
		foundComb->seqArray[seqIdx++] = currSeq;
		foundComb->seqArray[seqIdx++] = currSeq + 1;
		foundComb->seqArray[seqIdx++] = currSeq + 2;
	}
	
	// 更新牌面统计：每组减少3张，序号后移
	for (int i = 0; i < groupCount; i++) {
		cardFaceStat[index + i][FACESTAT_COUNT] -= 3;
		if (cardFaceStat[index + i][FACESTAT_COUNT] > 0) {
			cardFaceStat[index + i][FACESTAT_SEQ1] += 3;
		} else {
			cardFaceStat[index + i][FACESTAT_FACE] = -1;
		}
	}
	
	return 1;
}

// 复制组合体
void cloneOneComb( Comb *combSrc, Comb *combDst ) {
    combDst->typeId = combSrc->typeId;
    combDst->seqNum = combSrc->seqNum;
    combDst->maxFace = combSrc->maxFace;

    if (combSrc->seqNum > 0 && combSrc->seqArray != NULL) {
        // 分配内存
        combDst->seqArray = (int*)malloc(combSrc->seqNum * sizeof(int));
        if (combDst->seqArray == NULL) {
            perror("cloneOneComb: malloc seqArray failed");
            combDst->seqNum = 0; // 分配失败，置为无效
            return;
        }
        // 复制组合体中序号数组
        memcpy(combDst->seqArray, combSrc->seqArray, combSrc->seqNum * sizeof(int));
    } else {
        // 原Comb无效
        combDst->seqArray = NULL;
        combDst->seqNum = 0;
    }
}

// 展示组合体，反复调用，一次输出一个组合
void displayOneComb( int playerCards[], const Comb* oneComb ){
	printf("[");
	 if (oneComb == NULL || oneComb->seqArray == NULL || oneComb->seqNum == 0) {
		 printf("invalid]"); // 无效组合直接输出提示
		 return;
	}
	int index,Id;
	for (int i = 0 ;i < oneComb->seqNum ;i++) {
		index = oneComb->seqArray[i];
		Id = playerCards[index];
		displayOneCard(Id);
		if (i != oneComb->seqNum - 1) {
			printf(" ");
		}
	}
	printf("]");
}

// 置零组合体并释放空间
void destroyOneComb( Comb* currComb ) {
    if (currComb == NULL) {
    	return;
	}
    if (currComb->seqArray != NULL) {
        free(currComb->seqArray);
        currComb->seqArray = NULL;
    }
    currComb->typeId = TYPE_NULL;
    currComb->seqNum = 0;
    currComb->maxFace = -1;
}
