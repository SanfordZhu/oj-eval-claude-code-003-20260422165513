#include <bits/stdc++.h>
using namespace std;

struct ProblemState {
    int wrong_before = 0;
    bool solved = false;
    int solve_time = 0;
    bool frozen = false;
    vector<pair<string,int>> freeze_subs; // status, time during freeze
};

struct Team {
    string name;
    vector<ProblemState> probs;
    int solved_cnt = 0;
    long long penalty = 0;
    vector<int> solved_times; // descending
    int last_rank = 0; // ranking after last FLUSH
};

struct Submission { string team; int pid; string status; int time; };

int M = 0;
bool started = false;
bool frozen = false;
int duration_time = 0;

unordered_map<string,int> team_idx;
vector<Team> teams;
vector<Submission> submissions;

inline int pid_from_char(char c){ return c - 'A'; }

void recompute_metrics(){
    for(auto &t: teams){
        t.solved_cnt = 0;
        t.penalty = 0;
        t.solved_times.clear();
        for(int i=0;i<M;i++){
            auto &p = t.probs[i];
            if(p.solved && !p.frozen){
                t.solved_cnt++;
                t.penalty += 20LL * p.wrong_before + p.solve_time;
                t.solved_times.push_back(p.solve_time);
            }
        }
        sort(t.solved_times.begin(), t.solved_times.end(), greater<int>());
    }
}

bool rank_less(const Team* a, const Team* b){
    if(a->solved_cnt != b->solved_cnt) return a->solved_cnt > b->solved_cnt;
    if(a->penalty != b->penalty) return a->penalty < b->penalty;
    size_t na = a->solved_times.size(), nb = b->solved_times.size();
    size_t n = max(na, nb);
    for(size_t i=0;i<n;i++){
        int va = (i<na? a->solved_times[i]: INT_MIN);
        int vb = (i<nb? b->solved_times[i]: INT_MIN);
        if(va != vb) return va < vb;
    }
    return a->name < b->name;
}

vector<Team*> current_order(){
    vector<Team*> arr; arr.reserve(teams.size());
    for(auto &t: teams) arr.push_back(&t);
    sort(arr.begin(), arr.end(), [](const Team* a, const Team* b){ return rank_less(a,b); });
    return arr;
}

void assign_ranks(const vector<Team*> &ord){
    for(size_t i=0;i<ord.size();i++) ord[i]->last_rank = (int)i+1;
}

void assign_lex_ranks(){
    vector<Team*> arr; arr.reserve(teams.size());
    for(auto &t: teams) arr.push_back(&t);
    sort(arr.begin(), arr.end(), [](const Team* a, const Team* b){ return a->name < b->name; });
    assign_ranks(arr);
}

void print_scoreboard(const vector<Team*> &ord){
    for(size_t i=0;i<ord.size();i++){
        Team *t = ord[i];
        cout<<t->name<<" "<<i+1<<" "<<t->solved_cnt<<" "<<t->penalty;
        for(int j=0;j<M;j++){
            auto &p = t->probs[j];
            cout<<" ";
            if(p.frozen){
                int y = (int)p.freeze_subs.size();
                if(p.wrong_before==0) cout<<"0/"<<y;
                else cout<<"-"<<p.wrong_before<<"/"<<y;
            }else{
                if(p.solved){
                    if(p.wrong_before==0) cout<<"+";
                    else cout<<"+"<<p.wrong_before;
                }else{
                    if(p.wrong_before==0) cout<<".";
                    else cout<<"-"<<p.wrong_before;
                }
            }
        }
        cout<<"\n";
    }
}

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string cmd;
    while(cin>>cmd){
        if(cmd=="ADDTEAM"){
            string name; cin>>name;
            if(started){ cout<<"[Error]Add failed: competition has started.\n"; continue; }
            if(team_idx.count(name)){ cout<<"[Error]Add failed: duplicated team name.\n"; continue; }
            Team t; t.name=name; t.probs.clear();
            teams.push_back(t);
            team_idx[name]=(int)teams.size()-1;
            cout<<"[Info]Add successfully.\n";
        }else if(cmd=="START"){
            string DURATION; cin>>DURATION; cin>>duration_time; string PROBLEM; cin>>PROBLEM; cin>>M;
            if(started){ cout<<"[Error]Start failed: competition has started.\n"; continue; }
            started=true;
            for(auto &t: teams){ t.probs.assign(M, ProblemState()); }
            assign_lex_ranks();
            cout<<"[Info]Competition starts.\n";
        }else if(cmd=="SUBMIT"){
            string prob; cin>>prob; string BY; cin>>BY; string team; cin>>team; string WITH; cin>>WITH; string status; cin>>status; string AT; cin>>AT; int time; cin>>time;
            int pid = pid_from_char(prob[0]);
            submissions.push_back({team,pid,status,time});
            Team &t = teams[team_idx[team]];
            ProblemState &p = t.probs[pid];
            if(!p.solved){
                if(!frozen){
                    if(status=="Accepted"){ p.solved=true; p.solve_time=time; }
                    else { p.wrong_before++; }
                }else{
                    // only unsolved problems before freeze can be frozen
                    p.frozen = true;
                    p.freeze_subs.emplace_back(status,time);
                }
            }
            // if solved before freeze, submissions during freeze do not change scoreboard state
        }else if(cmd=="FLUSH"){
            recompute_metrics();
            auto ord = current_order();
            assign_ranks(ord);
            cout<<"[Info]Flush scoreboard.\n";
        }else if(cmd=="FREEZE"){
            if(frozen){ cout<<"[Error]Freeze failed: scoreboard has been frozen.\n"; continue; }
            frozen = true;
            cout<<"[Info]Freeze scoreboard.\n";
        }else if(cmd=="SCROLL"){
            if(!frozen){ cout<<"[Error]Scroll failed: scoreboard has not been frozen.\n"; continue; }
            recompute_metrics();
            auto ord = current_order();
            assign_ranks(ord);
            cout<<"[Info]Scroll scoreboard.\n";
            print_scoreboard(ord);

            auto has_frozen = [&](Team* t){
                for(int i=0;i<M;i++) if(t->probs[i].frozen) return true; return false;
            };

            while(true){
                Team* target = nullptr;
                int old_idx = -1;
                for(int i=(int)ord.size()-1;i>=0;i--){
                    if(has_frozen(ord[i])){ target = ord[i]; old_idx = i; break; }
                }
                if(!target) break;
                int pick = -1;
                for(int i=0;i<M;i++){ if(target->probs[i].frozen){ pick=i; break; } }
                ProblemState &p = target->probs[pick];
                // apply freeze submissions
                int wrong_during = 0;
                bool acc_found = false; int acc_time = 0;
                for(auto &fs: p.freeze_subs){
                    if(!acc_found){
                        if(fs.first=="Accepted"){ acc_found = true; acc_time = fs.second; }
                        else wrong_during++;
                    }
                }
                if(acc_found){
                    p.solved = true;
                    p.solve_time = acc_time;
                    p.wrong_before += wrong_during;
                }
                p.frozen = false;
                p.freeze_subs.clear();

                // recompute order
                recompute_metrics();
                auto ord_after = current_order();
                // find new index of target
                int new_idx = -1;
                for(int i=0;i<(int)ord_after.size();i++) if(ord_after[i]==target){ new_idx = i; break; }
                if(new_idx < old_idx){
                    string replaced = ord[ new_idx ]->name; // team previously at that position
                    cout<<target->name<<" "<<replaced<<" "<<target->solved_cnt<<" "<<target->penalty<<"\n";
                }
                ord = move(ord_after);
            }
            // final scoreboard
            recompute_metrics();
            ord = current_order();
            assign_ranks(ord);
            print_scoreboard(ord);
            frozen = false;
        }else if(cmd=="QUERY_RANKING"){
            string team; cin>>team;
            if(!team_idx.count(team)){ cout<<"[Error]Query ranking failed: cannot find the team.\n"; continue; }
            cout<<"[Info]Complete query ranking.\n";
            if(frozen){ cout<<"[Warning]Scoreboard is frozen. The ranking may be inaccurate until it were scrolled.\n"; }
            cout<<team<<" NOW AT RANKING "<<teams[team_idx[team]].last_rank<<"\n";
        }else if(cmd=="QUERY_SUBMISSION"){
            string team; cin>>team; string WHERE; cin>>WHERE; string PROBLEM_EQ; cin>>PROBLEM_EQ; string problemToken; cin>>problemToken; string AND; cin>>AND; string STATUS_EQ; cin>>STATUS_EQ; string statusToken; cin>>statusToken;
            if(!team_idx.count(team)){ cout<<"[Error]Query submission failed: cannot find the team.\n"; continue; }
            cout<<"[Info]Complete query submission.\n";
            int pid_filter = -1;
            if(problemToken!="ALL") pid_filter = pid_from_char(problemToken[0]);
            string status_filter = statusToken;
            Submission found{"",-1,"",-1};
            for(int i=(int)submissions.size()-1;i>=0;i--){
                auto &s = submissions[i];
                if(s.team!=team) continue;
                if(pid_filter!=-1 && s.pid!=pid_filter) continue;
                if(status_filter!="ALL" && s.status!=status_filter) continue;
                found = s; break;
            }
            if(found.pid==-1){
                cout<<"Cannot find any submission.\n";
            }else{
                char pc = char('A'+found.pid);
                cout<<team<<" "<<pc<<" "<<found.status<<" "<<found.time<<"\n";
            }
        }else if(cmd=="END"){
            cout<<"[Info]Competition ends.\n";
            break;
        }
    }
    return 0;
}
