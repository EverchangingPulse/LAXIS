#include "ide_host.hpp"
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sys/wait.h>

using namespace lisp;
namespace fs=std::filesystem;

static std::string readFile(const fs::path& path){
    std::ifstream input(path,std::ios::binary);
    return {std::istreambuf_iterator<char>(input),{}};
}

static void writeFile(const fs::path& path,const std::string& value){
    std::ofstream output(path,std::ios::binary|std::ios::trunc);
    output<<value;
    if(!output)throw Error("Unable to write "+path.string());
}

static std::string shellQuote(const std::string& value){
    std::string result="'";
    for(char ch:value)if(ch=='\'')result+="'\\''";else result+=ch;
    return result+"'";
}

static std::string textValue(const Value& value){
    if(auto text=std::get_if<Text>(&value.data))return *text->storage;
    throw Error("Expected text in Git panel model");
}

static void require(bool condition,const std::string& message){
    if(!condition)throw Error(message);
}

static std::string replaceOne(std::string source,const std::string& before,const std::string& after){
    const auto position=source.find(before);
    require(position!=std::string::npos,"Fixture replacement not found");
    source.replace(position,before.size(),after);
    return source;
}

struct ShellResult {
    std::string output;
    int status;
};

class GitPanelTest {
    fs::path root,repository,workspace,log;
    IdeHost host;
    Value model;
    bool initialized=false;
    int checks=0;
    std::string lastEvent, lastArgument;

    static bool findNode(const Value& node,const std::string& role,const std::string& event,const std::string& argument){
        if(!is_list(node))return false;
        const auto fields=list(node);
        if(fields.size()<7)return false;
        if((role.empty()||textValue(fields[2])==role)
            &&(event.empty()||textValue(fields[4])==event)
            &&(argument.empty()||textValue(fields[5])==argument))return true;
        if(is_list(fields[6]))for(const auto& child:list(fields[6]))if(findNode(child,role,event,argument))return true;
        return false;
    }

    static std::string nodeArgument(const Value& node,const std::string& role){
        if(!is_list(node))return "";
        const auto fields=list(node);
        if(fields.size()<7)return "";
        if(textValue(fields[2])==role)return textValue(fields[5]);
        if(is_list(fields[6]))for(const auto& child:list(fields[6])){
            auto result=nodeArgument(child,role);
            if(!result.empty())return result;
        }
        return "";
    }

    ShellResult shell(const std::string& command){
        auto script="cd "+shellQuote(repository.string())+" && export NATIVE_LISP_WORKSPACE="+shellQuote(workspace.string())+
            " GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 && (\n"+command+"\n) >"+shellQuote(log.string())+" 2>&1";
        int result=std::system(script.c_str());
        if(result<0||!WIFEXITED(result))throw Error("Git fixture shell failed to run");
        return {readFile(log),WEXITSTATUS(result)};
    }

    std::string transcript(const std::string& command){
        const auto result=shell(command);
        return "$ "+command+"\n"+result.output+"\n[exit "+std::to_string(result.status)+"]";
    }

    std::string git(const std::string& command){
        auto result=shell("git "+command);
        require(result.status==0,"Fixture Git command failed: "+command+"\n"+result.output);
        return result.output;
    }

    void dispatch(const std::string& event,const std::string& arg){
        auto buffer=initialized?textValue(list(model).at(3)):"";
        try{
            model=host.dispatch(event,arg,buffer);
            initialized=true;
        }catch(const std::exception& error){
            throw Error("Dispatch "+event+" failed: "+error.what()+"\nArgument: "+arg);
        }
    }

    void drive(){
        for(int i=0;i<12;i++){
            const auto action=list(list(model).at(2));
            if(action.empty()||textValue(action[0])!="git-shell")return;
            dispatch("git-result",transcript(textValue(action.at(2))));
        }
        throw Error("Git panel shell workflow failed to settle");
    }

    void send(const std::string& event,const std::string& arg=""){
        lastEvent=event;
        lastArgument=arg;
        dispatch(event,arg);
        drive();
    }

    void expect(bool condition,const std::string& label){
        if (!condition) throw Error(label+"\nCheck: "+std::to_string(checks+1)+"\nEvent: "+lastEvent+"\nArgument: "+lastArgument);
        ++checks;
    }

    void expectModel(const std::string& text){
        auto actual=IdeHost::json(model);
        if (actual.find(text)==std::string::npos) expect(false,"Model missing "+text+"\nRendered model: "+actual);
        else expect(true,"Model contains "+text);
    }

    bool hasFile(const std::string& path){
        return findNode(list(model).at(1),"","git-file-selected",path);
    }

    std::string selectValue(const std::string& expectedEvent,const std::string& label){
        const auto action=list(list(model).at(2));
        require(action.size()>=4&&textValue(action[0])=="choose"&&textValue(action[2])==expectedEvent,"Expected selector "+expectedEvent+"\nActual action: "+repr(list(model).at(2))+"\nModel: "+IdeHost::json(model));
        for(const auto& choice:list(action[3])){
            const auto entry=list(choice);
            if(textValue(entry[0]).find(label)!=std::string::npos)return textValue(entry[1]);
        }
        throw Error("Missing Git selector option: "+label);
    }

    void partial(const std::string& operation,const std::string& hunk,const std::string& line){
        send("git-partial-operation",operation);
        send("git-partial-hunk-selected",hunk);
        auto selected=line=="hunk"?"hunk":selectValue("git-partial-line-selected",line);
        send("git-partial-line-selected",selected);
        if(operation=="revert")send("git-partial-confirm","yes");
    }

    std::string indexFile(const std::string& file){
        return git("show "+shellQuote(":"+file));
    }

public:
    GitPanelTest(const fs::path& directory,const std::string& source):
        root(directory),repository(root/"repository"),workspace(root/"workspace"),log(root/"shell-result.txt"),host(workspace,source){
        fs::create_directories(repository);
    }

    int run(){
        const std::string tracked="tracked file.lisp",untracked="new file.lisp",staged="staged.lisp",mixed="mixed.lisp",conflict="conflict.lisp";
        std::string base;
        for(int i=1;i<=30;i++)base+="line "+std::to_string(i)+"\n";
        const std::string first=replaceOne(base,"line 2\n","two-new\n");
        const std::string modified=replaceOne(first,"line 25\n","later-new\n");
        git("init -q -b main");
        git("config user.name 'Git Panel Test'");
        git("config user.email git-panel-test@example.invalid");
        git("config core.autocrlf false");
        git("config commit.gpgsign false");
        git("config core.hooksPath /dev/null");
        writeFile(repository/tracked,base);
        writeFile(repository/staged,"base\n");
        writeFile(repository/mixed,"base\n");
        writeFile(repository/conflict,"base\n");
        git("add -- .");git("commit -qm base");
        git("switch -qc alien-auth");
        writeFile(repository/".gitdep","(depends)\n");
        writeFile(repository/"alien-auth.lisp","(def auth 1)\n");
        git("add -- .");git("commit -qm auth");
        git("switch -qc alien-feature main");
        writeFile(repository/".gitdep","(depends \"alien-auth\")\n");
        writeFile(repository/"alien-feature.lisp","(defn feature () auth)\n");
        git("add -- .");git("commit -qm feature");
        git("switch -q main");
        writeFile(repository/tracked,modified);
        writeFile(repository/untracked,"first\nsecond\nthird\n");
        writeFile(repository/staged,"staged\n");
        writeFile(repository/mixed,"staged\n");
        git("add -- staged.lisp mixed.lisp");
        writeFile(repository/mixed,"working\n");

        send("init","(360 780 \"Git panel test\")");
        send("git-target-selected",repository.string());
        const auto alienHead=git("rev-parse HEAD");
        const auto alienStatus=git("status --porcelain");
        const auto alienIndex=git("write-tree");
        send("alien-menu");
        expect(selectValue("alien-choice","Plan inheritance")=="plan","Alien inheritance action");
        send("alien-plan","(structural-plan ((A f nil nil (present (f 1 2)) (present (f 10 2))) (B f nil nil (present (f 1 2)) (present (f 1 20)))) (A B) ((f (present (f 1 2)))))");
        expectModel("Alien Git Tools");
        expectModel("(f 10 20)");
        send("alien-plan","(plan ((A a nil (MISSING) (absent) (present 1))) (A) nil)");
        expectModel("missing-edit");
        const std::string alienHistory="(history ((A f nil nil (absent) (present (defn f () 1)))))";
        send("alien-save-history",alienHistory);
        auto alienRef=git("for-each-ref --format='%(refname)' refs/alien/history/");
        expect(!alienRef.empty()&&alienRef.find("refs/alien/history/")==0,"Alien history saved as Git reference");
        alienRef=alienRef.substr(0,alienRef.find('\n'));
        expect(git("cat-file blob "+shellQuote(alienRef)).find("(defn f () 1)")!=std::string::npos,"Alien history contains inert source data");
        send("alien-save-history",alienHistory);
        expect(git("for-each-ref --format='%(refname)' refs/alien/history/")==alienRef+"\n","Identical history save is idempotent");
        send("alien-read-history",alienRef);
        expectModel("history");
        send("alien-merge-preview","(\"main\" \"main\")");
        expect(git("rev-parse HEAD")==alienHead&&git("status --porcelain")==alienStatus&&git("write-tree")==alienIndex,"Alien operations leave HEAD, index and working tree unchanged");
        const std::string workspaceRef="refs/alien/workspaces/integration/current";
        send("alien-compose","(\"integration\" \"main\" \"alien-feature\")");
        expect(selectValue("alien-confirm","Apply local workspace")=="yes","Composition requires approval");
        expect(shell("git show-ref --verify --quiet "+workspaceRef).status!=0,"Preview has not created a workspace");
        send("alien-confirm","no");
        expect(shell("git show-ref --verify --quiet "+workspaceRef).status!=0,"Cancellation does not create a workspace");
        send("alien-compose","(\"integration\" \"main\" \"alien-feature\")");
        send("alien-confirm","yes");
        auto composed=git("rev-parse "+workspaceRef);
        expect(git("show "+workspaceRef+":alien-auth.lisp")=="(def auth 1)\n","Transitive .gitdep branch is composed");
        expect(git("show "+workspaceRef+":alien-feature.lisp")=="(defn feature () auth)\n","Selected branch is composed");
        expect(shell("git cat-file -e "+workspaceRef+":.gitdep").status!=0,"Branch manifest is not inherited as source");
        send("alien-materialize","(\"integration\" \"@current\" ((E1 \"alien-auth.lisp\" 1 \"(def auth 1)\" \"(def auth 2)\" nil) (E2 \"alien-feature.lisp\" 1 \"(defn feature () auth)\" \"(defn feature () (+ auth 1))\" nil)) (E2))");
        expect(selectValue("alien-confirm","Apply local workspace")=="yes","Materialization requires approval");
        expect(git("rev-parse "+workspaceRef)==composed,"Materialization preview is read only");
        send("alien-confirm","yes");
        auto materialized=git("rev-parse "+workspaceRef);
        expect(git("show "+workspaceRef+":alien-auth.lisp")=="(def auth 2)\n","Inferred exact-line dependency materialized");
        expect(git("show "+workspaceRef+":alien-feature.lisp")=="(defn feature () (+ auth 1))\n","Requested edit materialized");
        send("alien-undo","integration");send("alien-confirm","yes");
        expect(git("rev-parse "+workspaceRef)==composed,"Undo restores previous composition");
        send("alien-undo","integration");send("alien-confirm","yes");
        expect(git("rev-parse "+workspaceRef)==alienHead,"Second undo restores base");
        send("alien-redo","integration");send("alien-confirm","yes");
        expect(git("rev-parse "+workspaceRef)==composed,"First redo restores composition");
        send("alien-redo","integration");send("alien-confirm","yes");
        expect(git("rev-parse "+workspaceRef)==materialized,"Second redo restores materialized state");
        expect(git("rev-parse HEAD")==alienHead&&git("status --porcelain")==alienStatus&&git("write-tree")==alienIndex,"Workspace operations preserve active branch, index and dirty files");
        send("git-changes");
        expect(hasFile(tracked)&&hasFile(untracked)&&hasFile(staged)&&hasFile(mixed),"All changed files are visible");
        send("git-file-filter","staged");
        expect(hasFile(staged)&&hasFile(mixed)&&!hasFile(tracked)&&!hasFile(untracked),"Staged filter includes mixed status");
        send("git-file-filter","unstaged");
        expect(hasFile(tracked)&&hasFile(mixed)&&!hasFile(staged)&&!hasFile(untracked),"Unstaged filter includes mixed status");
        send("git-file-filter","untracked");
        expect(hasFile(untracked)&&!hasFile(tracked)&&!hasFile(staged),"Untracked filter");
        send("git-file-filter","all");
        send("git-file-selected",tracked);
        expectModel("two-new");
        expectModel("later-new");

        partial("stage","0","+two-new");
        expect(indexFile(tracked)==replaceOne(base,"line 2\n","line 2\ntwo-new\n"),"Stage one added line only");
        expect(readFile(repository/tracked)==modified,"Partial stage preserves working file");
        partial("unstage","0","-two-new");
        expect(indexFile(tracked)==base,"Unstage one line only");

        partial("stage","0","hunk");
        expect(indexFile(tracked)==first,"Stage first hunk without second");
        partial("unstage","0","hunk");
        expect(indexFile(tracked)==base,"Unstage first hunk");

        send("git-partial-operation","stage");
        send("git-partial-hunk-selected","0");
        writeFile(repository/tracked,replaceOne(modified,"two-new\n","changed-after-selection\n"));
        send("git-partial-line-selected","hunk");
        expect(indexFile(tracked)==base,"Stale patch did not modify index");
        expectModel("Changes no longer match the inspected snapshot");
        writeFile(repository/tracked,modified);
        send("git-diff-refresh");

        partial("revert","1","hunk");
        expect(readFile(repository/tracked)==first,"Revert selected second hunk only");
        expect(indexFile(tracked)==base,"Revert hunk does not alter index");
        partial("revert","0","-two-new");
        expect(readFile(repository/tracked)==replaceOne(base,"line 2\n",""),"Revert one added line without reverting the deletion");
        partial("revert","0","+line 2");
        expect(readFile(repository/tracked)==base,"Revert selected deleted line");

        send("git-file-selected",untracked);
        partial("stage","0","+second");
        expect(indexFile(untracked)=="second\n","Stage one line of a new file");
        expect(readFile(repository/untracked)=="first\nsecond\nthird\n","Partial new file stage preserves all working content");
        send("git-file-selected",untracked);
        partial("unstage","0","hunk");
        expect(git("ls-files -- "+shellQuote(untracked)).empty(),"Unstage new file hunk");

        send("git-file-selected",untracked);
        send("git-revert-file-operation","clean");
        send("git-revert-file-confirm","no");
        expect(fs::exists(repository/untracked),"Cancel keeps untracked file");
        send("git-revert-file-operation","clean");
        writeFile(repository/untracked,"changed after confirmation\n");
        send("git-revert-file-confirm","yes");
        expect(fs::exists(repository/untracked),"Stale file deletion refused");
        send("git-diff-refresh");
        send("git-file-selected",untracked);
        send("git-revert-file-operation","clean");
        send("git-revert-file-confirm","yes");
        expect(!fs::exists(repository/untracked),"Confirmed untracked file deletion");

        writeFile(repository/tracked,first);
        git("add -- "+shellQuote(tracked));
        writeFile(repository/tracked,modified);
        send("git-diff-refresh");
        send("git-file-selected",tracked);
        send("git-revert-file-operation","worktree");
        send("git-revert-file-confirm","yes");
        expect(readFile(repository/tracked)==first&&indexFile(tracked)==first,"Whole-file unstaged revert preserves index");
        send("git-revert-file-operation","head");
        send("git-revert-file-confirm","yes");
        expect(readFile(repository/tracked)==base&&indexFile(tracked)==base,"Whole-file HEAD revert resets file and index");

        auto watcher=nodeArgument(list(model).at(1),"shell-watch");
        expect(!watcher.empty(),"Visible working-tree view exposes a quiet watch command");
        auto before=transcript(watcher);
        writeFile(repository/tracked,first);
        auto after=transcript(watcher);
        expect(before!=after&&after.ends_with("[exit 0]"),"External change changes repository fingerprint");
        send("git-watch-result",after);
        expect(hasFile(tracked),"Watcher refreshes changed-file list");
        send("git-file-selected",tracked);
        watcher=nodeArgument(list(model).at(1),"shell-watch");
        before=transcript(watcher);
        writeFile(repository/tracked,modified);
        after=transcript(watcher);
        expect(before!=after,"Watcher detects edits even when status code is unchanged");
        send("git-watch-result",after);
        expectModel("later-new");
        send("git-auto-toggle");
        expect(nodeArgument(list(model).at(1),"shell-watch").empty(),"Watch can be disabled");

        auto trim=[](std::string value){while(!value.empty()&&(value.back()=='\n'||value.back()=='\r'))value.pop_back();return value;};
        auto common=trim(git("rev-parse HEAD:conflict.lisp"));
        auto ours=trim(shell("printf 'ours\\n' | git hash-object -w --stdin").output);
        auto theirs=trim(shell("printf 'theirs\\n' | git hash-object -w --stdin").output);
        git("update-index --force-remove -- conflict.lisp");
        auto stages="100644 "+common+" 1\tconflict.lisp\n100644 "+ours+" 2\tconflict.lisp\n100644 "+theirs+" 3\tconflict.lisp\n";
        expect(shell("printf '%s' "+shellQuote(stages)+" | git update-index --index-info").status==0,"Create real unmerged index entries");
        writeFile(repository/conflict,"<<<<<<< ours\nours\n=======\ntheirs\n>>>>>>> theirs\n");
        send("git-diff-refresh");
        send("git-file-filter","conflicted");
        expect(hasFile(conflict)&&!hasFile(tracked)&&!hasFile(staged),"Conflicted filter");
        send("git-file-selected",conflict);
        send("git-partial-menu");
        expectModel("non-conflicted working-tree file");
        send("git-action-selected","conflict-management");
        send("git-conflict-selected",conflict);
        expectModel("Stage 2");expectModel("Stage 3");expectModel("ours");expectModel("theirs");
        send("git-conflict-view-mode","base");
        expectModel("base");
        send("git-conflict-resolve","theirs");
        send("git-admin-confirm","no");
        expect(!git("ls-files -u -- conflict.lisp").empty(),"Cancel preserves conflict index");
        send("git-conflict-resolve","theirs");
        send("git-admin-confirm","yes");
        expect(git("ls-files -u -- conflict.lisp").empty()&&indexFile(conflict)=="theirs\n","Accept theirs resolves and stages file");
        git("branch old-test-branch");
        send("git-admin-branch-action","rename");
        send("git-admin-branch-selected","refs/heads/old-test-branch");
        send("git-admin-name","renamed-test-branch");
        send("git-admin-confirm","yes");
        expect(git("branch --list renamed-test-branch").find("renamed-test-branch")!=std::string::npos,"Rename branch");
        send("git-admin-branch-action","delete");
        send("git-admin-branch-selected","refs/heads/renamed-test-branch");
        send("git-admin-confirm","yes");
        expect(git("branch --list renamed-test-branch").empty(),"Delete merged local branch");
        send("git-admin-tag-action","create-tag");
        send("git-admin-name","git-panel-test");
        send("git-admin-commit-sha","HEAD");
        send("git-admin-confirm","yes");
        expect(git("tag --list git-panel-test")=="git-panel-test\n","Create tag");
        send("git-admin-tag-action","delete-tag");
        send("git-admin-tag-selected","refs/tags/git-panel-test");
        send("git-admin-confirm","yes");
        expect(git("tag --list git-panel-test").empty(),"Delete local tag");
        send("git-admin-remote-action","add");
        send("git-admin-name","test");
        send("git-admin-url","https://github.com/example/example.git");
        send("git-admin-confirm","yes");
        expect(git("remote get-url test")=="https://github.com/example/example.git\n","Add HTTPS remote");
        send("git-admin-remote-action","remove-remote");
        send("git-admin-remote-selected","test");
        send("git-admin-confirm","yes");
        expect(git("remote").empty(),"Remove remote");
        writeFile(repository/"history-old.txt","initial\n");
        git("add -- history-old.txt");
        git("commit -qm history-initial");
        expect(shell("for i in $(seq 1 55); do printf '%s\\n' \"$i\" >> history-old.txt; git commit -qm history-page-$i -- history-old.txt || exit 1; done").status==0,"Create history across page boundaries");
        auto oldestHistory=trim(git("rev-parse HEAD~54"));
        git("mv history-old.txt history-new.txt");
        git("commit -qm history-renamed");
        send("git-action-selected","history-browser");
        expectModel("Commit history");expectModel("git-report-commit");expectModel("Page 1");expectModel("history-page-55");
        expect(!findNode(list(model).at(1),"","git-report-commit",oldestHistory),"First page is bounded");
        send("git-history-page","next");
        expectModel("Page 2");expect(findNode(list(model).at(1),"","git-report-commit",oldestHistory),"Older commit is selectable on page two");
        send("git-history-page","next");
        expectModel("Page 2");
        send("git-history-page","previous");
        expectModel("Page 1");expectModel("history-page-55");
        send("git-history-filter","message");
        send("git-history-filter-value-message","history-page-55");
        expectModel("Page 1");expectModel("history-page-55");
        send("git-history-page","next");
        expectModel("Page 1");
        send("git-action-selected","file-history");
        send("git-history-file-path","history-new.txt");
        expectModel("File history");expectModel("history-renamed");expectModel("Page 1");
        send("git-history-page","next");
        expectModel("Page 2");expectModel("history-initial");
        expect(findNode(list(model).at(1),"","git-report-commit",oldestHistory),"File history follows renames across pages");
        send("git-action-selected","reflog");
        expectModel("Reflog");expectModel("git-report-commit");expectModel("Page 1");
        send("git-history-page","next");
        expectModel("Page 2");
        send("git-history-page","refresh");
        expectModel("Page 1");
        auto incoming=trim(git("commit-tree HEAD~1^{tree} -p HEAD~1 -m incoming-fixture"));
        git("branch upstream-fixture "+incoming);
        git("branch --set-upstream-to=upstream-fixture main");
        send("git-action-selected","divergence");
        expectModel("Incoming / outgoing commits");expectModel("OUTGOING COMMITS");expectModel("INCOMING COMMITS");expectModel("git-report-commit");
        expect(findNode(list(model).at(1),"","git-report-commit",incoming),"Incoming commit selectable");
        auto outgoing=trim(git("rev-parse HEAD"));
        send("git-report-commit",outgoing);
        expect(selectValue("git-report-operation","Inspect commit")=="show","Outgoing commit can be inspected");
        send("git-report-operation","show");
        expectModel("history-renamed");
        git("branch --unset-upstream main");
        send("git-admin-patch-action","export-worktree");
        send("git-admin-patch-path","changes.patch");
        send("git-admin-confirm","yes");
        expect(fs::exists(repository/"changes.patch"),"Export patch");
        auto patch=readFile(repository/"changes.patch");
        send("git-admin-patch-action","export-index");
        send("git-admin-patch-path","changes.patch");
        send("git-admin-confirm","yes");
        expect(readFile(repository/"changes.patch")==patch,"Patch export never overwrites");
        git("add -A -- .");git("commit -qm pre-rebase-fixture");
        auto rebaseBase=trim(git("rev-parse HEAD"));
        for(const auto& name:{"rebase-a","rebase-b","rebase-c","rebase-d","rebase-e"}){
            writeFile(repository/name,name);
            git("add -- "+std::string(name));git("commit -qm "+std::string(name));
        }
        auto rebaseHead=trim(git("rev-parse HEAD"));
        send("git-admin-integration","interactive-rebase");
        send("git-rebase-base",rebaseBase);
        auto firstTodo=selectValue("git-rebase-selection","rebase-a");
        send("git-rebase-selection",firstTodo);send("git-rebase-edit","down");
        auto movedTodo=selectValue("git-rebase-selection","rebase-a");
        send("git-rebase-selection",movedTodo);send("git-rebase-edit","fixup");
        send("git-rebase-selection",selectValue("git-rebase-selection","rebase-c"));send("git-rebase-edit","drop");
        send("git-rebase-selection",selectValue("git-rebase-selection","rebase-e"));send("git-rebase-edit","edit");
        send("git-rebase-selection","start");
        send("git-admin-confirm","no");
        expect(trim(git("rev-parse HEAD"))==rebaseHead,"Cancel does not rewrite history");
        send("git-rebase-selection","start");
        send("git-admin-confirm","yes");
        expect(fs::exists(repository/".git/rebase-merge"),"Interactive rebase stops for edit");
        expect(trim(git("rev-parse laxis/recovery-"+rebaseHead))==rebaseHead,"Rebase recovery branch preserves original HEAD");
        send("git-admin-integration","rebase-continue");send("git-admin-confirm","yes");
        expect(trim(git("rev-list --count "+rebaseBase+"..HEAD"))=="3","Reorder, fixup, drop and edit produce three commits");
        expect(!fs::exists(repository/"rebase-c")&&fs::exists(repository/"rebase-a")&&fs::exists(repository/"rebase-b"),"Rebase retains selected changes and drops selected commit");
        for(int i=0;i<8;i++){
            writeFile(repository/"bisect-version",std::to_string(i));
            git("add -- bisect-version");git("commit -qm bisect-version-"+std::to_string(i));
        }
        auto bisectBad=trim(git("rev-parse HEAD"));
        auto bisectGood=trim(git("rev-parse HEAD~7"));
        auto expectedBad=trim(git("rev-parse HEAD~3"));
        send("git-action-selected","bisect");send("git-bisect-action","start");
        send("git-bisect-good",bisectGood);send("git-bisect-bad",bisectBad);send("git-admin-confirm","yes");
        auto identifiedFirstBad = [&] {
            auto log = git("bisect log");
            for (auto marker : {"# first bad commit: [", "# first 'bad' commit: ["})
                if (log.find(std::string(marker) + expectedBad + "]") != std::string::npos) return true;
            return false;
        };
        for(int i=0;i<8&&!identifiedFirstBad();i++){
            send("git-action-selected","bisect");
            send("git-bisect-action",std::stoi(readFile(repository/"bisect-version"))<4?"good":"bad");
            send("git-admin-confirm","yes");
        }
        expect(identifiedFirstBad(),"Bisect identifies first bad commit");
        send("git-action-selected","bisect");send("git-bisect-action","reset");send("git-admin-confirm","yes");
        expect(trim(git("rev-parse HEAD"))==bisectBad,"Bisect reset restores original HEAD");
        writeFile(repository/"bisect-version","stash-change");
        writeFile(repository/"stash-other","other");
        git("add -- stash-other");
        send("git-action-selected","stash-save");send("git-stash-save-mode","all");
        send("git-stash-save-message","named-fixture");send("git-admin-confirm","yes");
        auto stashHash=trim(git("rev-parse stash@{0}"));
        expect(git("stash list").find("named-fixture")!=std::string::npos,"Named stash exists");
        send("git-stash-management-action","stash-file");send("git-stash-entry-selected","stash@{0}");
        send("git-stash-path","bisect-version");send("git-admin-confirm","yes");
        expect(readFile(repository/"bisect-version")=="stash-change"&&!fs::exists(repository/"stash-other"),"Selective stash applies only the chosen tracked path");
        git("restore -- bisect-version");
        send("git-stash-management-action","stash-apply-index");send("git-stash-entry-selected","stash@{0}");send("git-admin-confirm","yes");
        expect(git("diff --cached --name-only").find("stash-other")!=std::string::npos,"Stash apply restores original index");
        git("restore --staged --worktree -- stash-other");git("restore -- bisect-version");
        send("git-stash-management-action","stash-drop");send("git-stash-entry-selected","stash@{0}");
        writeFile(repository/"bisect-version","newer");git("stash push -m newer");
        send("git-admin-confirm","yes");
        expect(trim(git("rev-parse stash@{1}"))==stashHash,"Stale stash drop is rejected");
        send("git-stash-management-action","stash-drop");send("git-stash-entry-selected","stash@{1}");send("git-admin-confirm","yes");
        expect(git("stash list").find("named-fixture")==std::string::npos,"Confirmed stash drop removes selected entry");
        auto linked=(root/"linked-fixture").string();
        send("git-worktree-action","create");
        send("git-worktree-directory","linked-fixture");
        send("git-worktree-branch","linked-fixture-branch");
        send("git-admin-confirm","yes");
        expect(fs::is_directory(linked),"Worktree created in a sibling directory");
        send("git-worktree-action","switch");
        send("git-worktree-selected",linked);
        expectModel(linked);
        send("git-target-selected",repository.string());
        writeFile(fs::path(linked)/"bisect-version","dirty");
        send("git-worktree-action","remove");send("git-worktree-selected",linked);send("git-admin-confirm","yes");
        expect(fs::exists(linked),"Dirty worktree removal refused");
        git("-C "+shellQuote(linked)+" restore -- bisect-version");
        send("git-worktree-action","remove");send("git-worktree-selected",linked);send("git-admin-confirm","yes");
        expect(!fs::exists(linked)&&!git("branch --list linked-fixture-branch").empty(),"Clean worktree removed without deleting its branch");
        auto dependency=root/"dependency-fixture";
        expect(shell("git init -q -b main "+shellQuote(dependency.string())).status==0,"Create dependency fixture");
        git("-C "+shellQuote(dependency.string())+" config user.name Fixture");
        git("-C "+shellQuote(dependency.string())+" config user.email fixture@example.invalid");
        writeFile(dependency/"file","dependency");
        git("-C "+shellQuote(dependency.string())+" add file");
        git("-C "+shellQuote(dependency.string())+" commit -qm dependency");
        git("-c protocol.file.allow=always submodule add -- "+shellQuote(dependency.string())+" 'deps with space'");
        git("commit -qm dependency-fixture");
        send("git-submodule-action","sync");
        send("git-submodule-selected","deps with space");send("git-admin-confirm","yes");
        expectModel("[exit 0]");
        writeFile(repository/"deps with space"/"file","dirty");
        send("git-submodule-action","deinit");
        send("git-submodule-selected","deps with space");send("git-admin-confirm","yes");
        expect(fs::exists(repository/"deps with space"/"file"),"Dirty submodule deinitialization refused");
        git("-C 'deps with space' restore -- file");
        send("git-submodule-action","deinit");send("git-submodule-selected","deps with space");send("git-admin-confirm","yes");
        expect(!fs::exists(repository/"deps with space"/"file"),"Clean submodule deinitialized");
        send("git-submodule-action","update");send("git-submodule-selected","deps with space");send("git-admin-confirm","yes");
        expect(readFile(repository/"deps with space"/"file")=="dependency","Submodule reinitialized from cached objects");
        auto oldSubmoduleHead=trim(git("-C 'deps with space' rev-parse HEAD"));
        writeFile(dependency/"file","dependency-v2");
        git("-C "+shellQuote(dependency.string())+" commit -qam dependency-v2");
        auto newSubmoduleHead=trim(git("-C "+shellQuote(dependency.string())+" rev-parse HEAD"));
        git("-C 'deps with space' -c protocol.file.allow=always fetch origin");
        git("update-index --cacheinfo "+shellQuote("160000,"+newSubmoduleHead+",deps with space"));
        git("commit -qm dependency-pin-updated");
        send("git-submodule-action","update");send("git-submodule-selected","deps with space");send("git-admin-confirm","yes");
        expect(readFile(repository/"deps with space"/"file")=="dependency-v2","Existing submodule updates to the new pinned commit");
        expect(trim(git("-C 'deps with space' rev-parse laxis/recovery-"+oldSubmoduleHead))==oldSubmoduleHead,"Submodule recovery branch preserves prior HEAD");
        git("remote add origin https://github.com/example/example.git");
        auto apiAction=[&](const std::string& method,const std::string& endpoint,const std::string& bodyPart=""){
            auto action=list(list(model).at(2));
            expect(action.size()==5&&textValue(action[0])=="github-api"&&textValue(action[1])==method&&textValue(action[2])==endpoint,"GitHub action uses exact method and endpoint");
            expect(textValue(action[3]).find(bodyPart)!=std::string::npos,"GitHub action body matches selected operation");
            return textValue(action[4]);
        };
        send("git-action-selected","github-management");
        expect(selectValue("github-menu-action","Open pull requests")=="pulls","GitHub management menu");
        send("github-menu-action","pulls");
        auto requestId=apiAction("GET","/repos/example/example/pulls?per_page=20&page=1&state=open");
        send("github-result",requestId+"0\n200\n[]");
        expect(!findNode(list(model).at(1),"","github-selected","7"),"Stale GitHub result ignored");
        send("github-result",requestId+"\n200\n[{\"number\":7,\"title\":\"Fixture PR\"}]");
        send("github-selected",selectValue("github-selected","Fixture PR"));
        requestId=apiAction("GET","/repos/example/example/pulls/7");
        auto prHead=trim(git("rev-parse HEAD"));
        send("github-result",requestId+"\n200\n{\"number\":7,\"title\":\"Fixture PR\",\"state\":\"open\",\"body\":\"Description\",\"head\":{\"sha\":\""+prHead+"\",\"ref\":\"feature\"},\"base\":{\"ref\":\"main\"}}");
        send("github-detail-action","approve");send("github-review-body","Reviewed");
        send("github-confirmed","no");
        expect(list(list(model).at(2)).empty(),"Cancel review creates no remote mutation");
        send("github-detail-action","merge");send("github-merge-method","squash");send("github-confirmed","yes");
        requestId=apiAction("PUT","/repos/example/example/pulls/7/merge",prHead);
        send("github-result",requestId+"\n200\n{\"merged\":true}");
        expectModel("operation accepted");
        send("github-menu-action","issues");
        requestId=apiAction("GET","/repos/example/example/issues?per_page=20&page=1&state=open");
        send("github-result",requestId+"\n200\n[{\"number\":8,\"title\":\"Fixture issue\"},{\"number\":9,\"title\":\"Not issue\",\"pull_request\":{}}]");
        send("github-selected",selectValue("github-selected","Fixture issue"));
        requestId=apiAction("GET","/repos/example/example/issues/8");
        send("github-result",requestId+"\n200\n{\"number\":8,\"title\":\"Fixture issue\",\"body\":\"Details\"}");
        send("github-detail-action","issue-comment");send("github-issue-comment","Comment");send("github-confirmed","yes");
        requestId=apiAction("POST","/repos/example/example/issues/8/comments","Comment");
        send("github-result",requestId+"\n201\n{\"id\":11}");
        send("github-menu-action","runs");
        requestId=apiAction("GET","/repos/example/example/actions/runs?per_page=20&page=1");
        send("github-result",requestId+"\n200\n{\"workflow_runs\":[{\"id\":42,\"name\":\"Fixture build\",\"status\":\"completed\",\"conclusion\":\"failure\"}]}");
        send("github-selected",selectValue("github-selected","Fixture build"));
        requestId=apiAction("GET","/repos/example/example/actions/runs/42");
        send("github-result",requestId+"\n200\n{\"id\":42,\"name\":\"Fixture build\",\"status\":\"completed\",\"conclusion\":\"failure\"}");
        send("github-detail-action","rerun");send("github-confirmed","yes");
        requestId=apiAction("POST","/repos/example/example/actions/runs/42/rerun-failed-jobs");
        send("github-result",requestId+"\n201\n{}");
        return checks;
    }
};

int main(int argc,char** argv){
    if(argc!=2)return 2;
    auto root=fs::temp_directory_path()/("laxis-git-panel-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try{
        fs::create_directories(root);
        GitPanelTest test(root,readFile(argv[1]));
        auto checks=test.run();
        fs::remove_all(root);
        std::cout<<checks<<" Git panel integration checks passed\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<error.what()<<"\n";
        fs::remove_all(root);
        return 1;
    }
}
