package org.nativelisp.studio;

import java.util.*;

final class EditDiff {
    private static final long MAX_CELLS=2000000;
    private static final int MAX_DISPLAY=18000;
    private static List<String> lines(String s){
        if(s.isEmpty())return Collections.emptyList();
        List<String> result=new ArrayList<>(Arrays.asList(s.split("(?<=\n)",-1)));
        if(result.get(result.size()-1).isEmpty())result.remove(result.size()-1);
        return result;
    }
    private static final class Result {
        int added,removed;boolean capped;StringBuilder body=new StringBuilder();
        void line(char type,String value,int row){
            if(type=='+')added++;else removed++;
            if(capped)return;
            String text=type+" "+row+" | "+(value.endsWith("\n")?value.substring(0,value.length()-1):value+" [no final newline]");
            if(body.length()+text.length()+1>MAX_DISPLAY){capped=true;return;}
            body.append(text).append('\n');
        }
    }
    static String between(String path,String before,String after){
        List<String> a=lines(before),b=lines(after);int start=0,ae=a.size(),be=b.size();
        while(start<ae&&start<be&&a.get(start).equals(b.get(start)))start++;
        while(ae>start&&be>start&&a.get(ae-1).equals(b.get(be-1))){ae--;be--;}
        int n=ae-start,m=be-start;Result r=new Result();boolean coarse=(long)(n+1)*(m+1)>MAX_CELLS;
        if(coarse||n==0||m==0){for(int i=start;i<ae;i++)r.line('-',a.get(i),i+1);for(int j=start;j<be;j++)r.line('+',b.get(j),j+1);}
        else{
            int[][] dp=new int[n+1][m+1];
            for(int i=n-1;i>=0;i--)for(int j=m-1;j>=0;j--)dp[i][j]=a.get(start+i).equals(b.get(start+j))?1+dp[i+1][j+1]:Math.max(dp[i+1][j],dp[i][j+1]);
            int i=0,j=0;while(i<n||j<m){if(i<n&&j<m&&a.get(start+i).equals(b.get(start+j))){i++;j++;}else if(i<n&&(j==m||dp[i+1][j]>=dp[i][j+1])){r.line('-',a.get(start+i),start+i+1);i++;}else{r.line('+',b.get(start+j),start+j+1);j++;}}
        }
        return "EDIT DIFF "+path+"\n+"+r.added+" added | -"+r.removed+" removed"+(coarse?" (large edit: changed block counts, not minimal)":"")+"\n"+r.body+(r.capped?"[diff display truncated; counts include all lines]\n":"");
    }
}
