#include <stdio.h>
#include <stdbool.h>
#include <time.h>
#include <stdlib.h>
#include <string.h> 
//gcc sample.c -o sample -fexec-charset=CP932   とすると日本語出せる.
//曜日は0=>日曜,6=>土曜で統一
//月は0->1月 　
static char* weekdayJa[] = {"\x1b[91m日\x1b[39m","\x1b[39m月","火","水","木","金","\x1b[94m土\x1b[39m"};// "\x1b[<色コード> 文字"で色変える.
static char* weekdayEn[] = {"\x1b[91mSun\x1b[39m","\x1b[39mMon","Tue","Wed","Thr","Fri","\x1b[94mSat\x1b[39m"};
static char* monthEn[] = {"January","February","March","April","May","June","July","August","September","October","November","December"};
static char* monthJa[] = {"睦月","如月","弥生","卯月","皐月","水無月","文月","葉月","長月","神無月","霜月","師走"};
static char **weekLangArray[] = {weekdayJa,weekdayEn};
static char **monthLangArray[] = {monthJa,monthEn};

static bool isSubstitudeArray[7] = {false,false,false,false,false,false};//振替休日を各月で持つ
static bool isSpecialArray[7] = {false,false,false,false,false,false};//国民の祝日を各月で持つ
static int markupArray[6]={-1,-1,-1,-1,-1,-1};

//Zeller  0 => 日曜,6 => 土曜
int Zeller(int y,int m,int d){
    int value;
    if (m == 1 || m == 2){
        y -= 1;
        m += 12;
    }
    int J = y / 100;
    int K = y % 100;
    value = (d + (13*(m+1) )/5 + K + (K/4) + (J/4) + 5*J + 6) % 7;
    return value;
}

bool IsLeapYear(int y){
    if (y % 400 == 0){return true;}
    else if (y % 100 == 0){return false;}
    else if (y % 4 == 0){return true;}
    return false;
}
int HowManyReapYaer(int y1,int y2){
    int value = (y1-y2)/4;
    for (int i=0;i<(y2-y1);i+=100){//%4000->false =>0.000029
        if (i%400 != 0){value++;}  //&%10000->false =>0.000001
    }
    for (int i=0;i<(y1-y2);i+=100){
        if (i%400 != 0){value--;}
    }
    return value;
}
int MonthDays(int m){
    switch (m){
    case 4: case 6: case 9: case 11: //30日のとき switchは横可(:が判別)
        return 30;
        break;
    case 2:
        return 28;//閏年以外の2月.
        break;
    default:
        return 31;
    }
}
//
int GapDays(int y,int m){
    int value = 0;
    if (m == 0){--y; m = 12;}
    for (int i=1;i<m;i++){
        if (i==2 && IsLeapYear(y)){value+=29;}
        else{value += MonthDays(i);}
    }
    return value;
}
struct tm* get_local_time() {     //GBTより
    time_t now;                   // 現在時刻を格納する変数
    time(&now);                   // 現在時刻を取得
    return localtime(&now);       // ローカルタイムに変換して返す
}

bool IsWeekDay(int start_week,int d,int target_num ,int target_week){//day は0~30の範囲
    if (target_week < start_week){target_num += 1;}
    return (d + start_week  == 7*(target_num-1) + target_week);
}//target_week=日曜(0->第一日曜,7->第2日曜).

int WeekDayNumber(int start_week,int target_num ,int target_week){//day は0~30の範囲 target_num(1~5) target_week(0~6)
    if (target_week < start_week){target_num += 1;}
    return 7*(target_num-1) + target_week - start_week ;
}//target_week=日曜(0->第一日曜,7->第2日曜).**1小さい

void PrintWeedDayDetail(int y,int m,int d){
    int num,week;
    const int start = Zeller(y,m,1);
    --d;//0~30に.
    for (int i=1;i<7;i++){
        if (i == 6){
            puts("無効な入力です:週が6週以上");
            return;
        }
        if (7*i > d){
            num = i;
            week = (d+start) % 7;
            break;
        }
    }
    // 0->日,1->月...6->土とする
    // d = d/7 + d%7である
    // d/7は第何週を表す d%7は(0~6)の曜日だ
    // 実際には月の始まりに誤差があるためそのズレがあるため、その分を足す
    // また、ズレは0-6なので、第何週は崩れない
    printf("%04d/%02d/%02dは、第%d%s曜日\n",y,m,d+1,num,weekLangArray[0][week]);
}

void PrintCountDays(int terget_y,int terget_m,int terget_d){
    struct tm*time_info = get_local_time();
    int toyear = 1900 + time_info->tm_year;
    int todays = time_info->tm_yday;// 1/1からの経過日数
    int number_days = 0;

    for(int i=1;i<terget_m;i++){
        if (i == 2 && IsLeapYear(terget_y)){number_days += 29;}
        else{number_days += MonthDays(i);}
    }
    number_days += terget_d-1;//その年の何日目かを計算(0~365)

    for (int i=toyear;i<terget_y;i++){//(今年< 目的年)な今年を0年として,目的年まで足す
        if (IsLeapYear(i)){number_days += 366;}
        else{number_days += 365;}
    }
    for (int i = terget_y;i<toyear;i++){//(目的年<今年)なら、目的年を0年として今日に365を足してく
        if (IsLeapYear(i)){todays += 366;}
        else{todays += 365;}
    }
    if(number_days>todays && terget_y >= toyear){//今年以降&&今日以降ならば未来
        printf("%04d/%02d/%02dは、%d日後\n",terget_y,terget_m,terget_d,abs(number_days-todays));
        return;
    }
    else{
        printf("%04d/%02d/%02dは、%d日前\n",terget_y,terget_m,terget_d,abs(todays-number_days));
        return;
    }
}
//1年は　365.242194 日、4年に一度366日になって矯正 より厳密にするには？
//1980/3/20.8431が春分の日
//1980/9/23.2488が秋分の日
int SpringDay(int y){//春分日を大まかに求める。精度高め
    double move = (y-1980)*0.24218425;//365.24149040 -6.15*10^(-6)[T日](Tはユリウス世紀数)=>365.24218425
    int reap_num = HowManyReapYaer(y,1980);//または、365.25636300+1.2*10^(-7)[T日]
    return (int) (20.8431 + move - reap_num);
}
int FallDay(int y){//ズレが0.00031日ある,3000年で1日進む
    double move = (y-1980)*0.24218425;
    int reap_num = HowManyReapYaer(y,1980);
    return (int) (23.2488 + move - reap_num);
}
bool IsHoliday(int m ,int d,int start_week){//dは1小さい数 d+1
    if (m == 1){
        if (d+1 == 1 || IsWeekDay(start_week,d,2,1)){return true;}
    }
    else if (m == 2){
        if (d+1 == 11 || d+1 == 23){return true;} 
    } 
    else if (m == 4 && d+1 == 29){ return true;}   
    else if (m == 5){
        if(d+1 == 3 || d+1 == 4 || d+1 == 5){return true;}
    } 
    else if (m == 7){
        if (IsWeekDay(start_week,d,3,1)){return true;}
    }
    else if (m == 8 && d+1 == 11){return true;}
    else if (m == 9){
        if (IsWeekDay(start_week,d,3,1)){return true;}
    }
    else if (m == 10){
        if (IsWeekDay(start_week,d,2,1)){return true;}
    }
    else if (m == 11){
        if (d+1 == 3 || d+1 == 23){return true;}
    }
    else if(m == 13 && d+1==1){return true;}//応急処置
    return false;   
}

void PrepareDayDetail(char* str,int thisyear,int thismonth,bool opt){
    int y,m,d;
    char *delimer ="/";
    y = atoi(strtok(str,delimer));
    m = atoi(strtok(NULL,delimer));
    d = atoi(strtok(NULL,delimer));
    if (d == 0){
        if (m != 0){
            markupArray[3] = m ,markupArray[4] = y ;
            d = m;
            m = y;
            y = thisyear;
        }
        else{
            markupArray[3] = y;
            d = y;
            m = thismonth;
            y = thisyear;
        }
    }
    else{
        markupArray[3] = d ,markupArray[4] = m ,markupArray[5] = y;
    }
    if (opt){
        markupArray[3] = d ,markupArray[4] = m ,markupArray[5] = y;
        PrintWeedDayDetail(y,m,d);
        PrintCountDays(y,m,d);
    }
}

void Print_label_ja(int y, int m,int startWeek,int row){
    for(int i=0;i<row;i++){
        if(m+i == 13){
            y++;
            m-=12;
            }
        //((m-1+i)%12 +1)    
        printf("%7d年%02d月 %6s   ",y,m+i,monthLangArray[0][m-1+i]);
    }
    printf("\n");
    for (int k=0;k<row;k++){
        for (int i=0;i<7;i++){
            printf("%2s ",weekLangArray[0][(i+startWeek)%7]);
        }
        printf("  ");
    }
    printf("\n");
}

void Print_label_en(int y, int m,int startWeek,int row){
    for(int i=0;i<row;i++){
        if(m+i == 13){
            y++;
            m-=12;
            }
        printf("    %-12s%-14d",monthLangArray[1][m-1+i],y);
    }
    printf("\n");
    for (int k=0;k<row;k++){
        for (int i=0;i<7;i++){
            printf("%3s ",weekLangArray[1][(i+startWeek)%7]);
        }
        printf("  ");
    }
    printf("\n");
}
void PrintDays(int y,int m ,int d,int week,int width,int gap,int row){//改行以外のプリント処理.
    int flag = 0;
    if(m >=13){
        y++;
        m-=12;
    }
    //フラグ管理
    if (IsHoliday(m,d,week)){
        flag = 2;
        isSpecialArray[row] = true;
        if((d+week) % 7 == 0){isSubstitudeArray[row] = true;}
    }
    else if(m == 3&&d+1 == SpringDay(y)){//秋分と春分は大まかなのでマゼンタ色で
        flag = 3;
        isSpecialArray[row] = true;
        if((d+week) % 7 == 0){isSubstitudeArray[row] = true;}
    }
    else if(m == 9 && d+1 == FallDay(y)){
        flag = 3;
        isSpecialArray[row] = true;
        if((d+week) % 7 == 0){isSubstitudeArray[row] = true;}
    }
    else if ((d+week) % 7 == 6){//土曜
        flag = 1;
    }
    else if ((d+week) % 7 == 0){//日曜
        flag = 2;
    }
    else if(isSubstitudeArray[row]){//振替休日   
        flag = 2;
        isSubstitudeArray[row] = false;
    }    
    else{
        if(isSpecialArray[row]){
            if(IsHoliday(m,d+1,week) || (m == 3&&d+2 == SpringDay(y)) ||(m == 9 && d+2 == FallDay(y))){
                flag = 2;
            }
            else{
                flag = 0;  
            }
        }
        else{    
            flag = 0;
        }
        isSpecialArray[row] = false;
    }
    if (d+1 == markupArray[0] && (m == markupArray[1] || markupArray[1] == -1)&& (y == markupArray[2] || markupArray[2] == -1)){
        flag = 5;
    }
    else if(d+1 == markupArray[3] && (m == markupArray[4] || markupArray[4] == -1)&& (y == markupArray[5] || markupArray[5] == -1)){
        flag = 4;
    }
    //プリント処理をまとめた
    switch (flag)
    {
    case 1://青
        printf("\x1b[94m%*d \x1b[39m",width,d+1+gap);
        break;
    case 2://赤
        printf("\x1b[91m%*d \x1b[39m",width,d+1+gap);
        break;
    case 3://マゼンタ
        printf("\x1b[95m%*d \x1b[39m",width,d+1+gap);     
        break;
    case 4://Markup
        printf("\x1b[43m%*d\x1b[49m ",width,d+1+gap); 
        break;
    case 5://today
        printf("\x1b[42m%*d\x1b[49m ",width,d+1+gap); 
        break;  
    default:
        printf("%*d\x1b[0m ",width,d+1+gap);
        break;
    }    
}

void PrintCalMain(int y,int m ,int startWeekDay,int row,int lang ,bool Ju){//横幅可変に表示できる(横幅の最大は6)
    int tmp_m=m,tmp_y=y;
    int max_day_Month[7] ={0,0,0,0,0,0,0};//-1~6 前の月の日付=0 ,今月 =1.
    int start_week_Month[7] ={0,0,0,0,0,0,0};//0~6 今月　= 0.
    for(int i=0;i<row+1;i++){
        if (tmp_m+i>=13){
            tmp_m -=12;
            tmp_y++;
        }
        start_week_Month[i] = Zeller(tmp_y,tmp_m+i,1);   

        if (tmp_m+i-1 == 2 && IsLeapYear(tmp_y)){max_day_Month[i] = 29;}//前の月見るために-1
        else{max_day_Month[i]  = MonthDays(tmp_m+i-1);}
    }

    tmp_m=m,tmp_y=y;
    if (lang==0&&!Ju){//Lang == 0&& !Ju.
        Print_label_ja(y,m,startWeekDay,row);
        for (int l=0;l<6;l++){//row (月は最大でも6行有れば表せるので6)
            for(int k=0;k<row;k++){//month
                if (l==0){
                    for (int i=(start_week_Month[k]-startWeekDay+7)%7;i>0;i--){
                        if (IsHoliday(m-1+k,max_day_Month[k]-i,(start_week_Month[k]-max_day_Month[k])%7)){
                            printf("\x1b[91m%2d \x1b[39m",max_day_Month[k]-i+1);
                        }
                        else{
                            printf("\x1b[30m%2d \x1b[39m",max_day_Month[k]-i+1);
                        }
                    }
                    for (int i=0;i<8;i++){
                        if((i+start_week_Month[k])%7 == startWeekDay&& i !=0){
                            printf("  ");
                            break;
                        }
                        else{    
                            PrintDays(y,m+k,i,start_week_Month[k],2,0,k);
                        }
                    }       
                }
                else if(l<4){
                    //S=0ならば、7*l -week[k] (左端を7kとする、月の開始曜日が0,1,2...6となるとき、左端が-0,-1,-2,..-6となればよい)
                    //week=0ならば、7*l+S (Sが0,1,2,...6 となると、その分左端が,+0,+1,+2...+6)
                    //2つ合わせて,7*l-(week-Start+7)%7
                    int Start_week =7*l - (start_week_Month[k]-startWeekDay+7)%7;
                    for(int i=0;i<7;i++){    
                        PrintDays(y,m+k,Start_week+i,start_week_Month[k],2,0,k);
                    }
                    printf("  ");
                }
                else{//4,5行目は、次の月を表示する分岐がある
                    int Start_week =7*l - (start_week_Month[k]-startWeekDay+7)%7;
                    if (Start_week<max_day_Month[k+1]){//４行目で月が終わるなら、５行目は空白
                        int max = 7;//次の月を追加しない場合は動かないようにするため(真下のfor文でbreakしない場合、max=7じゃないと勝手に+7個表示しちゃう)
                        for(int i=0;i<7;i++){    
                            if (Start_week+i<max_day_Month[k+1]){PrintDays(y,m+k,Start_week+i,start_week_Month[k],2,0,k);}
                            else{
                                max = i;
                                break;
                            }
                        }
                        for(int i=max;i<7;i++){
                            if (IsHoliday(m+k+1,(Start_week+i)%max_day_Month[k+1],(start_week_Month[k]+max_day_Month[k+1])%7)){
                                printf("\x1b[91m%2d \x1b[39m",(Start_week+i+1)%max_day_Month[k+1]);
                            }
                            else{
                                printf("\x1b[30m%2d \x1b[39m",(Start_week+i+1)%max_day_Month[k+1]);
                            }
                        }                
                    }
                    else{printf("%21s","");}//30,31がない場合は空白を埋める
                    printf("  ");
                }
            }
            printf("\n");
        }    
    }
    //英語版
    else{
        int Gap[8] ={0,0,0,0,0,0,0,0};//前後2か月見てる -1~7
        if(Ju){
            for(int i=0;i<row+2;i++){
                if(tmp_m+i==14){
                    tmp_y++;
                    tmp_m-=12;
                }
                Gap[i] = GapDays(tmp_y,tmp_m-1+i);
            }
        }
        Print_label_en(y,m,startWeekDay,row);
        for (int l=0;l<6;l++){//row
            for(int k=0;k<row;k++){//month
                if (l==0){
                    for (int i=(start_week_Month[k]-startWeekDay+7)%7;i>0;i--){
                        if (IsHoliday(m-1+k,max_day_Month[k]-i,(start_week_Month[k]-max_day_Month[k])%7)){
                            printf("\x1b[91m%3d \x1b[39m",max_day_Month[k]-i+1+Gap[k]);
                        }
                        else{
                            printf("\x1b[30m%3d \x1b[39m",max_day_Month[k]-i+1+Gap[k]);
                        }
                    }
                    for (int i=0;i<8;i++){
                        if((i+start_week_Month[k])%7 == startWeekDay&& i !=0){
                            printf("  ");
                            break;
                        }
                        else{    
                            PrintDays(y,m+k,i,start_week_Month[k],3,Gap[k+1],k);}
                    }       
                }
                else if(l<4){
                    //S=0ならば、7*l -week[k] (左端を7kとする、月の開始曜日が0,1,2...6となるとき、左端が-0,-1,-2,..-6となればよい)
                    //week=0ならば、7*l+S (Sが0,1,2,...6 となると、その分左端が,+0,+1,+2...+6)
                    //2つ合わせて,7*l-(week-Start+7)%7
                    int Start_week =7*l - (start_week_Month[k]-startWeekDay+7)%7;
                    for(int i=0;i<7;i++){    
                        PrintDays(y,m+k,Start_week+i,start_week_Month[k],3,Gap[k+1],k);
                    }
                    printf("  ");
                }
                else {
                    int Start_week =7*l - (start_week_Month[k]-startWeekDay+7)%7;
                    if (Start_week<max_day_Month[k+1]){
                        int max=7;//次の月を追加ない場合は動かないようにするため
                        for(int i=0;i<7;i++){    
                            if (Start_week+i<max_day_Month[k+1]){PrintDays(y,m+k,Start_week+i,start_week_Month[k],3,Gap[k+1],k);}
                            else{
                                max = i;
                                break;
                            }
                        }
                        for(int i=max;i<7;i++){
                            if (IsHoliday(m+k+1,(Start_week+i)%max_day_Month[k+1],(start_week_Month[k]+max_day_Month[k+1])%7)){
                                printf("\x1b[91m%3d \x1b[39m",(Start_week+i+1)%max_day_Month[k+1]+Gap[k+2]);
                            }
                            else{
                                printf("\x1b[30m%3d \x1b[39m",(Start_week+i+1)%max_day_Month[k+1]+Gap[k+2]);
                            }
                        }                
                    }
                    else{printf("%28s","");}//30,31がない場合は空白を埋める
                    printf("  ");
                }
            }
            printf("\n");
        }    
    }
}

void PreparePrintCal(int y,int m,int count,int startWeekDay,int lang,int row,bool isJulian){//Print_calに渡す変数を作る
    struct tm*tm_info = get_local_time();
    int thisyear = 1900 + tm_info->tm_year;
    int thismonth = 1 + tm_info->tm_mon;
    int today = tm_info->tm_mday;
    markupArray[2] = thisyear,markupArray[1] = thismonth,markupArray[0] = today;
    int month;
    if (m == 0){
        count = 12;
        month = 1;
    }
    else{month = m;}
    
    for (int i=0;i<count;i+=row){
        if(month+i >=13){
            y++;
            month-=12;
        }
        if(i+row<=count){PrintCalMain(y,month+i,startWeekDay,row,lang,isJulian);}
        else{PrintCalMain(y,month+i,startWeekDay,count-i,lang,isJulian);}
    }
}

void ShowHelp(){
    printf(
        "\n"
        "基本的な使い方\n"
        "./cal [年] [月] [連続表示月] [一週間の始まり] [オプション]\n"
        "第一引数がない場合今月のカレンダーを表示します\n"
        "年は任意の自然数(0以上)が入力可能ですが、改暦には対応していません\n"
        "月は(0~12)が入力可能で,0の場合 その年の1月から12月目まで全てのカレンダーを表示します\n"
        "連続表示月は1~30ヶ月です\n"
        "初期値は１です\n"
        "一週間の始まりは(0~6)が入力可能で、0が日曜日,1が月曜日...6が土曜日を指します\n"
        "初期値は0(日曜日から表示です)\n"
        "一週間のみ、入力値にたいしてmod7をしています。\n"
        "言語は0が日本語,それ以外が英語です\n"
        "初期値は日本語です\n"
        "オプション\n"
        "引数はオプションで直接入力できます\n"
        ".-en =>英語版で表示します\n"
        " -j =>ユリウス日付で表示します(英語版)\n"
        " -su =>日曜日から始めます\n"
        " -mo =>月曜日から始めます\n"
        " -tu =>火曜日から始めます\n"
        " -we =>水曜日から始めます\n"
        " -th =>木曜日から始めます\n"
        " -fr =>金曜日から始めます\n"
        " -sa =>土曜日から始めます\n"
        " -rely num =>[年]を相対年で設定します\n "
        " -relm num =>[月]を相対月で設定します表示\n"
        "注意  -rely -relm の順に使用してください\n"
        " -cont num =>[連続表示月]を設定します(1~30)\n"
        " -row num =>カレンダーの横に表示する数を設定します(1~6)\n"
        " -when yyyy/mm/dd =>対象の日が第何曜日か、と何日後(前)かを出力し、カレンダーに有ればマークします\n"
        " -mark yyyy/mm/dd =>対象の日をマークします\n"
        "yyyy,mmは省略した場合[年][月]が入ります,引数がない場合今月が入ります\n"
        "その他\n"
        " -help =>ヘルプを表示します\n"
        " -v => 現在のバージョンを表示します\n"
        "補足\n"
        "日本の祝日に対応しています\n"
        "ただし、春分の日と秋分の日はおおまかに求めています(マゼンタ色で表示します)\n"
        "また、祝日は祝日法が変わらないことを前提としています\n"
        "複数コマンドライン入力した場合、後半のコマンドが優先されます\n"
        "更新記録\n"
        "変数の衝突には気をつけよう!\n"
        "monthを(0~11)にしよう\n"
        "\n"
    );
}

void ShowVersion(){
    printf(
        "\n"
        "Version 2.7.3\n"
        "Last Update 2025/01/29\n"
        "アプデ内容・横幅を0~6で設定可能にした\n"
        "コード見やすくした\n"
        "\n"
    );
}

int main(int argc, char *argv[]){
    int startYear = -1;
    int startMonth = -1; 
    int startWeekDay = 0;//1=>月曜,(0,7)=>日曜とした
    int printLang = 0;
    int printCount = 1;
    int printRow = 1;
    int* inputArray[6] = {&startYear,&startMonth,&printCount,&startWeekDay,&printLang,&printRow};
    bool isJulian = false;
    char *endptr;
    struct tm*tm_info = get_local_time();
    int thisyear = 1900 + tm_info->tm_year;
    int thismonth = 1 + tm_info->tm_mon;
    startYear = thisyear;
    startMonth = thismonth;
    if (argc > 12){
        puts("引数が多すぎます");
        return 0;
    }
    if (argv[1] == NULL){
        PreparePrintCal(thisyear,thismonth,1,0,printLang,1,false);
        puts("具体的な使い方は./cal -help と入力するとわかります\n");
        return 0;
    }
    
    
    int max = (6 > argc)? argc:5;//数字が引数となる範囲までで一旦切る
    for (int i=1;i<max;i++){//atoi(argv[i])
        int tmp = strtol(argv[i],&endptr,0);//argv[i]をintに直し、成功・失敗状態をendptrに代入
        if (endptr == argv[i]){//コマンドラインに数字以外が来たら終了、コマンド判別に移行
            max = i;
            break;
        }
        *inputArray[i-1] = tmp;//char -> intにする 数字がない場合0 を返す
    }
    for(int i=max;i<argc;i++){
        //strcmp=>１文字ずつ比較する
        if(strcmp(argv[i],"-en") == 0){printLang = 1;}
        else if(strcmp(argv[i],"-ja") == 0){printLang = 0;}
        else if(strcmp(argv[i],"-su") == 0){startWeekDay = 0;}
        else if(strcmp(argv[i],"-mo") == 0){startWeekDay = 1;}
        else if(strcmp(argv[i],"-tu") == 0){startWeekDay = 2;}
        else if(strcmp(argv[i],"-we") == 0){startWeekDay = 3;}
        else if(strcmp(argv[i],"-th") == 0){startWeekDay = 4;}
        else if(strcmp(argv[i],"-fr") == 0){startWeekDay = 5;}
        else if(strcmp(argv[i],"-sa") == 0){startWeekDay = 6;}
        else if(strcmp(argv[i],"-j") == 0){isJulian = true;}
        else if(strcmp(argv[i],"-rely") == 0){
            if (argv[i+1] != NULL){
                startYear = thisyear + atoi(argv[i+1]);
                i++;
            }
        }
        else if(strcmp(argv[i],"-relm") == 0){
            if (argv[i+1] != NULL){
                int relative = atoi(argv[i+1]);
                if (relative>0){
                    startYear +=   relative / 12;
                    startMonth +=  relative % 12;
                    //次の年へ
                    if (startMonth>=13){
                        startYear++;
                        startMonth -= 12;
                    }   
                }
                else{
                    startYear -=  abs(relative) / 12;
                    startMonth -=  abs(relative) % 12;
                    if (startMonth<=0){
                        startYear--;
                        startMonth+=12;
                    }
                }
                i++;
            }
        }
        else if(strcmp(argv[i],"-cont") == 0){
            if (argv[i+1] != NULL){
                printCount = atoi(argv[i+1]);
                i++;
            }
        }
        else if(strcmp(argv[i],"-row") == 0){
            if (argv[i+1] != NULL){
                printRow = atoi(argv[i+1]);
                i++;
            }
        }
        else if(strcmp(argv[i],"-help") == 0){
            ShowHelp();
            return 0;
        }
        else if(strcmp(argv[i],"-v") == 0){
            ShowVersion();
            return 0;
        }
        else if(strcmp(argv[i],"-debug") == 0){
            printf("year=%d,month=%d,count=%d,week=%s,\n",startYear,startMonth,printCount,weekLangArray[printLang][startWeekDay]);
            puts("入力詳細");
            for (int k=0;k<argc;k++){
                printf("%d:%s\n",k,argv[k]);
            }
        }   
        else if (strcmp(argv[i],"-when") == 0){
            if (argv[i+1] != NULL){
                PrepareDayDetail(argv[i+1],startYear,startMonth,true);
                i++;
            }
            else{
                puts("-when の後に日付を入力してください(yyyy/mm/ddの形式)");
                return 0;
            }
        }
        else if (strcmp(argv[i],"-mark") == 0){
            if (argv[i+1] != NULL){
                PrepareDayDetail(argv[i+1],startYear,startMonth,false);
                i++;
            }
            else{
                puts("-mark の後に日付を入力してください(yyyy/mm/ddの形式)");
                return 0;
            }
        }
        else{
            printf(
                "%sは無効な入力です\n"
                "./cal -help と入力すれば使い方がわかります\n"
                ,argv[i]);
            return 0;
        }
    }
    if(0<=startYear && 0<=startMonth && startMonth <=12 && printCount < 31 && 0<printRow && printRow <7){
        PreparePrintCal(startYear,startMonth,printCount,abs(startWeekDay)%7,printLang,printRow,isJulian);
    }
    else{
        puts("無効な入力です(範囲外の入力)");
    }
    return 0;
}