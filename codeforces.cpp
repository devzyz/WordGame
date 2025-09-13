/*
	author: Zzzyz
*/

#include<bits/stdc++.h>
#include<sstream>
#include<cassert>
#define fi first
#define se second
#define i128 __int128
using namespace std;
typedef long long ll;
typedef double db;
typedef pair<int,int> PII;
const double eps=1e-7;
const int N=5e5+7 ,M=5e5+7, INF=0x3f3f3f3f,mod=1e9+7,mod1=998244353;
const long long int llINF=0x3f3f3f3f3f3f3f3f;
inline ll read() {ll x=0,f=1;char c=getchar();while(c<'0'||c>'9') {if(c=='-') f=-1;c=getchar();}
while(c>='0'&&c<='9') {x=(ll)x*10+c-'0';c=getchar();} return x*f;}
inline void write(ll x) {if(x < 0) {putchar('-'); x = -x;}if(x >= 10) write(x / 10);putchar(x % 10 + '0');}
inline void write(ll x,char ch) {write(x);putchar(ch);}
void stin() {freopen("in_put.txt","r",stdin);freopen("my_out_put1.txt","w",stdout);}
bool cmp0(int a,int b) {return a>b;}
template<typename T> T gcd(T a,T b) {return b==0?a:gcd(b,a%b);}
template<typename T> T lcm(T a,T b) {return a*b/gcd(a,b);}
void hack() {printf("\n----------------------------------\n");}

int T,hackT;
int n,m,k;

int getRand() {
	int minn = 0, maxn = 80;
	return ( rand() % (maxn - minn + 1) ) + minn;
}

void solve() {
	srand(time(0));
	map<int,int> st;
	vector<int> ans;
	for(int i = 1; i <= 9; i ++ ) {
		for(int j = 1; j <= 9; j ++ ) {
			ans.push_back(i * j);
			st[i * j] = 1;
		}
	}
	
	for (int i = 1; i <= 150; i ++ ) {
		int at = getRand(), bt = getRand(), ct = getRand();
		
		int a = ans[at], b = ans[bt], c = ans[ct];
		
		int x = rand() % 2, y = rand() % 2;
		
		if (x == 0) {
			if (y == 0) {
				if(st[a * b] && st[a * b * c]) {
					printf("%d x %d x %d = \n", a, b, c);
				} else i --;
			}else {
				if(st[a * b] && ( (a * b) % c) == 0 && st[a * b / c]) {
					printf("%d x %d / %d = \n", a, b, c);
				} else i --;
			}
		}else {
			if (y == 0) {
				if((a % b) == 0 && st[a / b] && st[a / b * c]) {
					printf("%d / %d x %d = \n", a, b, c);
				} else i --;
			}else {
				if((a % b) == 0 && st[a / b] && ((a % b) % c) == 0 && st[a / b / c]) {
					printf("%d / %d / %d = \n", a, b, c);
				} else i --;
			}
		}
	}
}   

int main() {
    // init();
     stin();
	ios::sync_with_stdio(false); 

//     scanf("%d",&T);
    T=1; 
    while(T--) hackT++,solve();
    
    return 0;       
}          
