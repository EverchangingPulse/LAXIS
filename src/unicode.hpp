#pragma once
#include "unicode_data.hpp"
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
namespace lisp::unicode {
inline bool scalar(uint32_t c) { return c<=0x10ffff && !(c>=0xd800 && c<=0xdfff); }
inline uint32_t next(std::string_view s,size_t& pos) {
    if(pos>=s.size())throw std::runtime_error("invalid UTF-8: unexpected end");
    auto c=static_cast<unsigned char>(s[pos++]);
    if(c<0x80)return c;
    unsigned n=0;uint32_t v=0,minimum=0;
    if(c>=0xc2&&c<=0xdf){n=1;v=c&31;minimum=0x80;}
    else if(c>=0xe0&&c<=0xef){n=2;v=c&15;minimum=0x800;}
    else if(c>=0xf0&&c<=0xf4){n=3;v=c&7;minimum=0x10000;}
    else throw std::runtime_error("invalid UTF-8 lead byte");
    for(unsigned i=0;i<n;++i){if(pos>=s.size())throw std::runtime_error("truncated UTF-8");auto b=static_cast<unsigned char>(s[pos++]);if((b&0xc0)!=0x80)throw std::runtime_error("invalid UTF-8 continuation");v=(v<<6)|(b&63);}
    if(v<minimum||!scalar(v))throw std::runtime_error("invalid Unicode scalar");
    return v;
}
inline void append(std::string& s,uint32_t c){
    if(!scalar(c))throw std::runtime_error("invalid Unicode scalar");
    if(c<0x80)s+=char(c);
    else if(c<0x800){s+=char(0xc0|(c>>6));s+=char(0x80|(c&63));}
    else if(c<0x10000){s+=char(0xe0|(c>>12));s+=char(0x80|((c>>6)&63));s+=char(0x80|(c&63));}
    else{s+=char(0xf0|(c>>18));s+=char(0x80|((c>>12)&63));s+=char(0x80|((c>>6)&63));s+=char(0x80|(c&63));}
}
inline std::vector<uint32_t> decode(std::string_view s){std::vector<uint32_t> out;size_t p=0;while(p<s.size())out.push_back(next(s,p));return out;}
inline bool valid(std::string_view s){try{size_t p=0;while(p<s.size())next(s,p);return true;}catch(const std::runtime_error&){return false;}}
inline std::vector<size_t> codepoint_offsets(std::string_view s){std::vector<size_t> out{0};size_t p=0;while(p<s.size()){next(s,p);out.push_back(p);}return out;}
template<size_t N> unsigned property(uint32_t c,const Range(&ranges)[N]){
    auto it=std::upper_bound(ranges,ranges+N,c,[](uint32_t value,const Range& r){return value<r.first;});
    if(it==ranges)return 0;--it;return c<=it->last?it->property:0;
}
enum G { Other,CR,LF,Control,Extend,ZWJ,RI,Prepend,SpacingMark,L,V,T,LV,LVT };
inline bool control(unsigned p){return p==CR||p==LF||p==Control;}
inline std::vector<size_t> grapheme_offsets(std::string_view s){
    auto cp=decode(s);auto offsets=codepoint_offsets(s);std::vector<size_t> result{0};
    if(cp.empty())return result;
    std::vector<unsigned> g,inc,ep;g.reserve(cp.size());inc.reserve(cp.size());ep.reserve(cp.size());
    for(auto c:cp){g.push_back(property(c,grapheme_properties));inc.push_back(property(c,indic_properties));ep.push_back(property(c,pictographic_properties));}
    size_t ri_run=g[0]==RI?1:0;bool pict_chain=ep[0]!=0,zwj_after_pict=false,indic_chain=inc[0]==1,indic_link=false;
    for(size_t i=1;i<cp.size();++i){auto a=g[i-1],b=g[i];bool join=false;
        if(a==CR&&b==LF)join=true;
        else if(control(a)||control(b))join=false;
        else if(a==L&&(b==L||b==V||b==LV||b==LVT))join=true;
        else if((a==LV||a==V)&&(b==V||b==T))join=true;
        else if((a==LVT||a==T)&&b==T)join=true;
        else if(b==Extend||b==ZWJ||b==SpacingMark||a==Prepend)join=true;
        else if(inc[i]==1&&indic_chain&&indic_link)join=true;
        else if(ep[i]&&a==ZWJ&&zwj_after_pict)join=true;
        else if(a==RI&&b==RI&&(ri_run%2)==1)join=true;
        if(!join)result.push_back(offsets[i]);
        ri_run=b==RI?ri_run+1:0;
        zwj_after_pict=b==ZWJ&&pict_chain;
        pict_chain=ep[i]||(b==Extend&&pict_chain);
        if(inc[i]==1){indic_chain=true;indic_link=false;}
        else if(inc[i]==3){indic_link=indic_chain;}
        else if(inc[i]!=2){indic_chain=false;indic_link=false;}
    }
    result.push_back(s.size());return result;
}
inline std::string slice(std::string_view s,const std::vector<size_t>& offsets,int64_t a,int64_t b){
    if(a<0||b<a||static_cast<uint64_t>(b)>=offsets.size())throw std::runtime_error("Unicode index out of range");
    return std::string(s.substr(offsets[a],offsets[b]-offsets[a]));
}
}
