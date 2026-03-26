#include "poker.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

// 跨平台恢复控制台输出的辅助函数
static void restore_stdout() {  
#ifdef _WIN32  // Windows系统
	freopen("CON", "w", stdout);
#else         // Linux/Mac系统
	freopen("/dev/tty", "w", stdout);
#endif
}

// 临时重定向stdout到临时文件（返回文件指针，用于后续读取）
FILE* redirect_stdout_to_tempfile(char* temp_filename) {
	// 生成临时文件名（改用run编号+时间戳，避免冲突，无需rand）
	static int temp_file_idx = 0;
	sprintf(temp_filename, "temp_strategy_%d.txt", temp_file_idx++); // 自增序号，绝对唯一
	// 重定向stdout到临时文件（w模式，清空后写入）
	FILE* fp_temp = freopen(temp_filename, "w", stdout);
	if (fp_temp == NULL) {
		perror("Failed to redirect to temp file");
		return NULL;
	}
	// 确保临时文件立即刷新
	setvbuf(fp_temp, NULL, _IONBF, 0);
	return fp_temp;
}

// 读取临时文件内容并输出到目标流（如stdout），然后删除临时文件
void replay_tempfile_content(const char* temp_filename, FILE* target_stream) {
	FILE* fp_temp = fopen(temp_filename, "r");
	if (fp_temp == NULL) {
		fprintf(stderr, "Warning: temp file %s not found (no process output)\n", temp_filename);
		return;
	}
	// 逐行读取并输出（确保缓冲区刷新）
	char buf[1024];
	while (fgets(buf, sizeof(buf), fp_temp) != NULL) {
		fputs(buf, target_stream);
		fflush(target_stream);
	}
	fclose(fp_temp);
	// 删除临时文件（跨平台兼容）
#ifdef _WIN32
	_unlink(temp_filename);
#else
	remove(temp_filename);
#endif
}

// 声明发牌结果保存/加载函数（需和你的实现一致）
void saveDecksToFile(const char* filename, int totalRuns);

/* run this program using the console pauser or add your own getch, system("pause") or input loop */
int main() {
	// ========== 关键修复1：初始化随机数种子（避免临时文件冲突） ==========
	srand((unsigned int)time(NULL));
	
	// 1. 定义胜率统计数组
	int winCount1[PLAYER_NUM] = {0};  // 策略1各玩家获胜次数
	int winCount2[PLAYER_NUM] = {0};  // 策略2各玩家获胜次数
	int winCount3[PLAYER_NUM] = {0};  // 策略3各玩家获胜次数
	
	// 新增：存储每局游戏的获胜结果（初始化全为-1，避免随机值）
	int results1[TOTAL_RUNS];  // 策略1每局获胜者
	int results2[TOTAL_RUNS];  // 策略2每局获胜者
	int results3[TOTAL_RUNS];  // 策略3每局获胜者
	memset(results1, -1, sizeof(results1));
	memset(results2, -1, sizeof(results2));
	memset(results3, -1, sizeof(results3));
	
	// 新增：存储结果不同的游戏序号
	int diff1_2[TOTAL_RUNS];   // 策略1与策略2结果不同的游戏序号
	int diff2_3[TOTAL_RUNS];   // 策略2与策略3结果不同的游戏序号
	int diff1_2_count = 0;     // 差异游戏数量计数
	int diff2_3_count = 0;
	
	// 2. 打开总结果文件（用于写入最终胜率对比）
	FILE *fp_total = fopen("poker_strategy_results.txt", "w");
	if (fp_total == NULL) {
		perror("Failed to create total result file");
		return 1;
	}
	// 确保总文件立即刷新
	setvbuf(fp_total, NULL, _IONBF, 0);
	
	// ====================== 第一步：生成并保存1000局发牌结果 ======================
	fprintf(stderr, "\n=== Generating %d deck results (fixed seed) ===\n", TOTAL_RUNS);
	// 生成并保存发牌结果到文件
	saveDecksToFile(DECK_FILE, TOTAL_RUNS);
	fprintf(stderr, "=== Deck results saved to: %s ===\n", DECK_FILE);
	
	// ====================== 策略1：使用保存的发牌结果运行 ======================
	fprintf(stderr, "\n=== Starting Strategy 1 (%d games) ===\n", TOTAL_RUNS);
	// 重定向stdout到策略1的详细日志文件（w模式，清空后写入）
	FILE *fp_process1 = freopen("poker_strategy1_process.txt", "w", stdout);
	if (fp_process1 == NULL) {
		perror("Failed to redirect stdout to strategy1 file");
		fclose(fp_total);
		return 1;
	}
	// 确保策略1日志文件立即刷新
	setvbuf(fp_process1, NULL, _IONBF, 0);
	
	// 写入策略1日志头部（立即刷新）
	fprintf(stdout, "=== Poker Game Strategy 1 Detailed Process ===\n");
	fprintf(stdout, "Total runs: %d | Using fixed deck file: %s\n\n", TOTAL_RUNS, DECK_FILE);
	fflush(stdout);
	
	// 运行策略1的所有比赛
	for (int run = 0; run < TOTAL_RUNS; run++) {
		fprintf(stdout, "---------- Game %d ----------\n", run + 1);
		fflush(stdout);
		
		// 调用策略1：传入局数、使用保存的发牌结果、发牌文件路径
		int winner = runSingleGame_strategy1(run, true, DECK_FILE);  
		results1[run] = winner;  // 关键修复2：给results1赋值（否则后续比较无意义）
		
		// 记录获胜结果（写入日志文件）
		if (winner >= 0 && winner < PLAYER_NUM) {
			winCount1[winner]++;
			fprintf(stdout, "Game %d Result: Winner = Player %c\n\n", run + 1, 'A' + winner);
		} else {
			fprintf(stdout, "Game %d Result: No winner (draw)\n\n", run + 1);
		}
		fflush(stdout);
		
		// 进度提示（通过stderr输出到控制台，不被重定向）
		if ((run + 1) % 100 == 0) {
			fprintf(stderr, "Strategy 1: Completed %d/%d games\n", run + 1, TOTAL_RUNS);
		}
	}
	
	// 恢复控制台输出，关闭策略1日志文件
	restore_stdout();
	fclose(fp_process1);
	
	// ====================== 策略2：使用相同发牌结果运行 ======================
	fprintf(stderr, "\n=== Starting Strategy 2 (%d games) ===\n", TOTAL_RUNS);
	// 重定向stdout到策略2的详细日志文件
	FILE *fp_process2 = freopen("poker_strategy2_process.txt", "w", stdout);
	if (fp_process2 == NULL) {
		perror("Failed to redirect stdout to strategy2 file");
		fclose(fp_total);
		return 1;
	}
	// 确保策略2日志文件立即刷新
	setvbuf(fp_process2, NULL, _IONBF, 0);
	
	// 写入策略2日志头部（立即刷新）
	fprintf(stdout, "=== Poker Game Strategy 2 Detailed Process ===\n");
	fprintf(stdout, "Total runs: %d | Using fixed deck file: %s\n", TOTAL_RUNS, DECK_FILE);
	fprintf(stdout, "Note: * indicates games with different results from Strategy 1\n\n");
	fflush(stdout);
	
	// 运行策略2的所有比赛（和策略1用完全相同的发牌结果）
	char temp_file[64]; // 扩大缓冲区，避免文件名截断
	for (int run = 0; run < TOTAL_RUNS; run++) {
		// ========== 步骤1：静默运行策略2，捕获过程到临时文件 ==========
		// 1.1 重定向stdout到临时文件（策略内部的printf会写到这里）
		FILE* fp_temp = redirect_stdout_to_tempfile(temp_file);
		if (fp_temp == NULL) {
			fprintf(stderr, "Skip Game %d: temp file redirect failed\n", run+1);
			continue;
		}
		
		// 1.2 静默运行策略2，只获取结果（过程写到临时文件）
		int winner = runSingleGame_strategy2(run, true, DECK_FILE);  
		results2[run] = winner;  // 赋值（此时比较才有效）
		
		// 1.3 强制刷新临时文件，关闭临时文件
		fflush(fp_temp);
		fclose(fp_temp);
		
		// 1.4 恢复stdout到策略2的日志文件（关键修复3：复用已打开的fp_process2，避免重新打开失败）
		FILE* fp_restore = freopen("poker_strategy2_process.txt", "a", stdout);
		if (fp_restore == NULL) { // 校验重定向是否成功
			fprintf(stderr, "Skip Game %d: restore stdout to strategy2 file failed\n", run+1);
			remove(temp_file);
			continue;
		}
		// 确保恢复后的流立即刷新
		setvbuf(stdout, NULL, _IONBF, 0);
		
		// ========== 步骤2：比较差异，输出带/不带星号的标题 ==========
		bool isDifferent = (results2[run] != results1[run]);
		if (isDifferent) {
			fprintf(stdout, "-------- *Game %d ---------\n", run + 1);
			diff1_2[diff1_2_count++] = run + 1;
		} else {
			fprintf(stdout, "---------- Game %d ----------\n", run + 1);
		}
		fflush(stdout);
		
		// ========== 步骤3：重放临时文件里的比赛过程到日志 ==========
		replay_tempfile_content(temp_file, stdout);
		
		// ========== 步骤4：记录获胜结果 + 进度提示 ==========
		if (winner >= 0 && winner < PLAYER_NUM) {
			winCount2[winner]++;
			fprintf(stdout, "Game %d Result: Winner = Player %c\n\n", run + 1, 'A' + winner);
		} else {
			fprintf(stdout, "Game %d Result: No winner (draw)\n\n", run + 1);
		}
		fflush(stdout);
		
		if ((run + 1) % 100 == 0) {
			fprintf(stderr, "Strategy 2: Completed %d/%d games\n", run + 1, TOTAL_RUNS);
		}
	}
	
	// 恢复控制台输出，关闭策略2日志文件
	restore_stdout();
	fclose(fp_process2);
	
	// ====================== 策略3：使用相同发牌结果运行 ======================
	fprintf(stderr, "\n=== Starting Strategy 3 (%d games) ===\n", TOTAL_RUNS);
	// 重定向stdout到策略3的详细日志文件（关键修复4：修正注释/提示文字错误）
	FILE *fp_process3 = freopen("poker_strategy3_process.txt", "w", stdout);
	if (fp_process3 == NULL) {
		perror("Failed to redirect stdout to strategy3 file"); // 修正：原是strategy2
		fclose(fp_total);
		return 1;
	}
	// 确保策略3日志文件立即刷新
	setvbuf(fp_process3, NULL, _IONBF, 0);
	
	// 写入策略3日志头部（立即刷新）
	fprintf(stdout, "=== Poker Game Strategy 3 Detailed Process ===\n");
	fprintf(stdout, "Total runs: %d | Using fixed deck file: %s\n", TOTAL_RUNS, DECK_FILE);
	fprintf(stdout, "Note: * indicates games with different results from Strategy 2\n\n");
	fflush(stdout);
	
	// 运行策略3的所有比赛（和策略1用完全相同的发牌结果）
	char temp_file3[64];
	for (int run = 0; run < TOTAL_RUNS; run++) {
		// 步骤1：静默运行策略3，捕获过程到临时文件
		FILE* fp_temp = redirect_stdout_to_tempfile(temp_file3);
		if (fp_temp == NULL) {
			fprintf(stderr, "Skip Game %d: temp file redirect failed\n", run+1);
			continue;
		}
		
		int winner = runSingleGame_strategy3(run, true, DECK_FILE);  
		results3[run] = winner;  // 先赋值
		
		// 强制刷新+关闭临时文件
		fflush(fp_temp);
		fclose(fp_temp);
		
		// 恢复stdout到策略3日志文件（关键修复）
		FILE* fp_restore3 = freopen("poker_strategy3_process.txt", "a", stdout);
		if (fp_restore3 == NULL) {
			fprintf(stderr, "Skip Game %d: restore stdout to strategy3 file failed\n", run+1);
			remove(temp_file3);
			continue;
		}
		setvbuf(stdout, NULL, _IONBF, 0);
		
		// 步骤2：比较差异，输出标题
		bool isDifferent = (results3[run] != results2[run]);
		if (isDifferent) {
			fprintf(stdout, "-------- *Game %d ---------\n", run + 1);
			diff2_3[diff2_3_count++] = run + 1;
		} else {
			fprintf(stdout, "---------- Game %d ----------\n", run + 1);
		}
		fflush(stdout);
		
		// 步骤3：重放比赛过程
		replay_tempfile_content(temp_file3, stdout);
		
		// 步骤4：记录结果 + 进度
		if (winner >= 0 && winner < PLAYER_NUM) {
			winCount3[winner]++;
			fprintf(stdout, "Game %d Result: Winner = Player %c\n\n", run + 1, 'A' + winner);
		} else {
			fprintf(stdout, "Game %d Result: No winner (draw)\n\n", run + 1);
		}
		fflush(stdout);
		
		if ((run + 1) % 100 == 0) {
			fprintf(stderr, "Strategy 3: Completed %d/%d games\n", run + 1, TOTAL_RUNS);
		}
	}
	
	// 恢复控制台输出，关闭策略3日志文件（关键修复5：修正注释错误）
	restore_stdout();
	fclose(fp_process3);
	
	// ====================== 统计胜率 + 写入总结果文件 ======================
	fprintf(fp_total, "=== Poker Game Strategy Comparison Results ===\n");
	fprintf(fp_total, "Total runs per strategy: %d\n", TOTAL_RUNS);
	fprintf(fp_total, "Deck file used: %s \n\n", DECK_FILE);
	
	
	// 1. 策略1胜率统计（写入总文件 + 控制台输出）
	fprintf(fp_total, "--- Strategy 1 Win Statistics ---\n");
	double rateA_1 = 0.0;
	for (int i = 0; i < PLAYER_NUM; i++) {
		double winRate1 = (double)winCount1[i] / TOTAL_RUNS * 100;
		fprintf(fp_total, "Player %c: Wins = %3d | Win Rate = %.2f%%\n", 'A' + i, winCount1[i], winRate1);
		printf("\nStrategy 1 - Player %c: Wins = %3d | Win Rate = %.2f%%\n", 'A' + i, winCount1[i], winRate1);
		if (i == 0) rateA_1 = winRate1; // 记录玩家A的胜率
	}
	
	// 2. 策略2胜率统计（写入总文件 + 控制台输出）
	fprintf(fp_total, "\n--- Strategy 2 Win Statistics ---\n");
	double rateA_2 = 0.0;
	for (int i = 0; i < PLAYER_NUM; i++) {
		double winRate2 = (double)winCount2[i] / TOTAL_RUNS * 100;
		fprintf(fp_total, "Player %c: Wins = %3d | Win Rate = %.2f%%\n", 'A' + i, winCount2[i], winRate2);
		printf("Strategy 2 - Player %c: Wins = %3d | Win Rate = %.2f%%\n", 'A' + i, winCount2[i], winRate2);
		if (i == 0) rateA_2 = winRate2; // 记录玩家A的胜率
	}
	
	// 3. 策略3胜率统计（写入总文件 + 控制台输出）（关键修复6：修正printf里的Strategy2为Strategy3）
	fprintf(fp_total, "\n--- Strategy 3 Win Statistics ---\n");
	double rateA_3 = 0.0;
	for (int i = 0; i < PLAYER_NUM; i++) {
		double winRate3 = (double)winCount3[i] / TOTAL_RUNS * 100;
		fprintf(fp_total, "Player %c: Wins = %3d | Win Rate = %.2f%%\n", 'A' + i, winCount3[i], winRate3);
		printf("Strategy 3 - Player %c: Wins = %3d | Win Rate = %.2f%%\n", 'A' + i, winCount3[i], winRate3); // 修正：原是Strategy2
		if (i == 0) rateA_3 = winRate3; // 记录玩家A的胜率
	}
	
	// 新增：写入差异游戏统计
	fprintf(fp_total, "--- Difference Statistics ---\n");
	fprintf(fp_total, "Games with different results (Strategy 1 vs 2): %d\n", diff1_2_count);
	for (int i = 0 ;i < diff1_2_count ;i++) {
		fprintf(fp_total, "%3d ",diff1_2[i]);
		if ((i + 1) % 20 == 0) {
			fprintf(fp_total, "\n");
		}
	}
	fprintf(fp_total, "\n\n");
	
	fprintf(fp_total, "Games with different results (Strategy 2 vs 3): %d\n", diff2_3_count);
	for (int i = 0 ;i < diff2_3_count ;i++) { // 关键修复7：原是diff1_2_count，改为diff2_3_count
		fprintf(fp_total, "%3d ",diff2_3[i]); // 关键修复8：原是diff1_2[i]，改为diff2_3[i]
		if ((i + 1) % 20 == 0) {
			fprintf(fp_total, "\n");
		}
	}
	fprintf(fp_total, "\n\n");
	
	// 3. 玩家A胜率对比（写入总文件 + 控制台输出）
	double rateDiff1 = rateA_2 - rateA_1;
	double rateDiff2 = rateA_3 - rateA_1;
	fprintf(fp_total, "\n--- Player A Win Rate Comparison ---\n");
	fprintf(fp_total, "Strategy 1 Win Rate: %.2f%%\n", rateA_1);
	fprintf(fp_total, "Strategy 2 Win Rate: %.2f%%\n", rateA_2);
	fprintf(fp_total, "Strategy 3 Win Rate: %.2f%%\n", rateA_3);
	if (rateDiff1 > 0) {
		fprintf(fp_total, "Player A's win rate INCREASED by %.2f percentage points (Strategy 2 vs 1)\n", rateDiff1);
		printf("\nPlayer A's win rate INCREASED by %.2f%% (Strategy 2 vs 1)\n", rateDiff1);
	} else if (rateDiff1 < 0) {
		fprintf(fp_total, "Player A's win rate DECREASED by %.2f percentage points (Strategy 2 vs 1)\n", -rateDiff1);
		printf("\nPlayer A's win rate DECREASED by %.2f%% (Strategy 2 vs 1)\n", -rateDiff1);
	} else {
		fprintf(fp_total, "Player A's win rate remained the same (Strategy 2 vs 1)\n");
		printf("\nPlayer A's win rate remained the same (Strategy 2 vs 1)\n");
	}
	
	if (rateDiff2 > 0) {
		fprintf(fp_total, "Player A's win rate INCREASED by %.2f percentage points (Strategy 3 vs 1)\n", rateDiff2);
		printf("\nPlayer A's win rate INCREASED by %.2f%% (Strategy 3 vs 1)\n", rateDiff2);
	} else if (rateDiff2 < 0) {
		fprintf(fp_total, "Player A's win rate DECREASED by %.2f percentage points (Strategy 3 vs 1)\n", -rateDiff2);
		printf("\nPlayer A's win rate DECREASED by %.2f%% (Strategy 3 vs 1)\n", -rateDiff2);
	} else {
		fprintf(fp_total, "Player A's win rate remained the same (Strategy 3 vs 1)\n");
		printf("\nPlayer A's win rate remained the same (Strategy 3 vs 1)\n");
	}
	
	// ====================== 收尾工作 ======================
	fclose(fp_total);
	printf("\nAll games completed!\n");
	printf("Strategy 1 details: poker_strategy1_process.txt\n");
	printf("Strategy 2 details: poker_strategy2_process.txt\n");
	printf("Strategy 3 details: poker_strategy3_process.txt\n");
	printf("Total statistics: poker_strategy_results.txt\n");
	printf("Deck results file: %s\n", DECK_FILE);
	
	return 0;
}
