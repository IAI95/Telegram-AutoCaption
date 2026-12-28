#pragma once
#include <ole2.h>
#include "clipboard.hpp"
namespace cy {
struct VideoDrop final : IDropTarget {
    using Callback=void (*)(vector<Video>,bool);
    Callback receive;
    ULONG count=1;
    bool supported=false;
    explicit VideoDrop(Callback received):receive(received){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void **p)override{
        if(!p)return E_POINTER;
        if(id==IID_IUnknown||id==IID_IDropTarget){*p=static_cast<IDropTarget*>(this);AddRef();return S_OK;}
        *p=nullptr;return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef()override{return ++count;}
    ULONG STDMETHODCALLTYPE Release()override{auto n=--count;if(!n)delete this;return n;}
    static FORMATETC format(){return {CF_HDROP,nullptr,DVASPECT_CONTENT,-1,TYMED_HGLOBAL};}
    HRESULT STDMETHODCALLTYPE DragEnter(IDataObject *obj,DWORD,POINTL,DWORD *effect)override{
        auto fmt=format();supported=obj&&obj->QueryGetData(&fmt)==S_OK;
        *effect=supported?(*effect&DROPEFFECT_COPY):DROPEFFECT_NONE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DragOver(DWORD,POINTL,DWORD *effect)override{
        *effect=supported?(*effect&DROPEFFECT_COPY):DROPEFFECT_NONE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DragLeave()override{supported=false;return S_OK;}
    HRESULT STDMETHODCALLTYPE Drop(IDataObject *obj,DWORD,POINTL,DWORD *effect)override{
        auto fmt=format(); STGMEDIUM m={}; vector<Video> videos;
        bool good=false;
        if((*effect&DROPEFFECT_COPY) && obj && SUCCEEDED(obj->GetData(&fmt,&m))){
            if(m.tymed==TYMED_HGLOBAL)good=readDrop((HDROP)m.hGlobal,videos);
            ReleaseStgMedium(&m);
        }
        *effect=good?DROPEFFECT_COPY:DROPEFFECT_NONE;
        supported=false;
        receive(std::move(videos),good);
        return S_OK;
    }
};
}
