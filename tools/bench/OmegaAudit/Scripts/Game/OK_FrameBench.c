// Development-only. Use a disposable solo profile and a fresh scenario.
// -omegaBenchmark quick or full takes control of F8 and closes the test client.
modded class OK_Kit
{
 protected bool benchInit, benchRun, benchQuick;
 protected int benchCount, benchStart, benchPrev, benchWindow, benchSample, benchKitMS, benchSlow, benchPhase;
 protected int benchPage=-1;
 protected int benchOpen;
 protected bool waitingForCatalog;
 protected ref array<int> benchTimes={};

 override void Tick(ChimeraCharacter ch,float dt)
 {
  if (!benchInit)
  {
   string mode;
   if (System.GetCLIParam("omegaBenchmark",mode))
   {
    benchQuick=mode=="quick";
    benchRun=benchQuick || mode=="full";
   }
   benchInit=true;
  }
  if (!benchRun)
  {
   super.Tick(ch,dt);
   return;
  }

  int now=System.GetTickCount();
  super.Tick(ch,dt);
  benchKitMS+=System.GetTickCount(now);
  if (waitingForCatalog && open && !stock.Loading())
  {
   PrintFormat("[OKTest] catalog %1 in %2 ms",stock.items.Count(),System.GetTickCount(benchOpen));
   waitingForCatalog=false;
  }
  benchCount++;
  if (benchCount<6) return;
  if (benchCount==6)
  {
   GetGame().GetMenuManager().CloseAllMenus();
   Close();
   god=true;
   benchStart=now;
   benchWindow=now;
   benchPrev=now;
   PrintFormat("[OKTest] bench at %1",ch.GetOrigin());
   return;
  }
  int elapsed=now-benchStart;
  int frame=now-benchPrev;
  benchPrev=now;
  benchTimes.Insert(frame);
  if (frame>=50) benchSlow++;
  if (now-benchWindow>=10000)
  {
   benchTimes.Sort();
   int size=benchTimes.Count();
   PrintFormat("[OKBench] %1 %2 %3 %4 %5 %6 %7 %8 %9",benchPhase,now-benchWindow,size,benchTimes[size*95/100],benchTimes[size*99/100],benchTimes[size-1],benchSlow,benchKitMS,open);
   benchTimes.Clear();
   benchSample++;
   benchWindow=now;
   benchSlow=0;
   benchKitMS=0;
   if (benchSample==EndWindow(2,3)) benchPhase=1;
   if (benchSample==EndWindow(6,12))
   {
    benchPhase=2;
    benchOpen=System.GetTickCount();
    Show();
    PrintFormat("[OKTiming] open %1 entries %2",System.GetTickCount(benchOpen),stock.items.Count());
    waitingForCatalog=true;
   }
   if (benchSample==EndWindow(9,18))
   {
    Close();
    benchPhase=3;
    guide=true;
    enemies=true;
    infinite=true;
    stamina=true;
    headLock=true;
    team.supply=true;
   }
   if (benchSample==EndWindow(13,27))
   {
    benchPhase=4;
    int reopen=System.GetTickCount();
    Show();
    PrintFormat("[OKTiming] reopen %1",System.GetTickCount(reopen));
   }
   if (benchSample==EndWindow(16,33))
   {
    benchRun=false;
    Close();
    PrintFormat("[OKTest] search passed %1",OK_SearchChecks.Run(stock));
    Print("[OKTest] DONE");
    GetGame().RequestClose();
   }
  }
  if (benchPhase==2 && open)
  {
   int page=elapsed/1200;
   if (page!=benchPage)
   {
    benchPage=page;
    stock.Scroll((page%30)*3);
    panel.Draw(this);
   }
  }
 }

 protected int EndWindow(int shortRun,int longRun)
 {
  if (benchQuick) return shortRun;
  return longRun;
 }
}

// Run only in a disposable profile after optional items have finished loading.
class OK_SearchChecks
{
 static bool Validate(OK_Stock list,string query,int mode,bool reverse=false,int pack=-1)
 {
  list.Choose(0);
  list.packFilter=pack;
  list.sortMode=OK_Stock.DEFAULT_ORDER;
  list.SortBy(mode);
  if (reverse) list.SortBy(mode);
  array<int> expected={};
  array<int> partial={};
  array<string> words={};
  string key=query;
  key.ToLower();
  key.Replace(".","");
  key.Replace("-","");
  key.Split(" ",words,true);
  int eligible=0;
  for (int i=0;i<list.items.Count();i++)
  {
   int id=i;
   if (mode!=OK_Stock.DEFAULT_ORDER)
   {
    if (!list.matches.IsIndexValid(i)) break;
    id=list.matches[i];
   }
   if (pack>=0 && list.packIDs[id]!=pack) continue;
   int hits=0;
   foreach (string word : words) if (list.keywords[id].Contains(word)) hits++;
   if (hits==words.Count())
   {
    expected.Insert(id);
    if (list.kinds[id]==0) eligible++;
   }
   else if (hits>0) partial.Insert(id);
  }
  list.query=query;
  list.Filter();
  PrintFormat("[OKSearch] %1 sort=%2 pack=%3 all=%4 partial=%5 bag=%6",query,mode,pack,list.allWords,list.matches.Count()-list.allWords,list.bagCount);
  if (list.allWords!=expected.Count() || list.bagCount!=eligible) return false;
  expected.InsertAll(partial);
  if (list.matches.Count()!=expected.Count()) return false;
  foreach (int index,int entry : expected) if (list.matches[index]!=entry) return false;
  return true;
 }

 static bool Run(OK_Stock list)
 {
  if (list.Loading()) return false;
  if (!Validate(list,"team fire US",0) || !list.allWords || list.matches.Count()==list.allWords) return false;
  if (!Validate(list,"M-16  4x20 ",1,true) || !list.allWords) return false;
  if (!Validate(list,"5.56 tracer",3)) return false;
  if (!Validate(list,"medic zzzzunmatched",2) || list.allWords || list.matches.IsEmpty()) return false;
  if (!Validate(list,"AK74 AK74",4,true) || list.matches.Count()!=list.allWords) return false;
  if (!Validate(list,"zzzzunmatched",0) || !list.matches.IsEmpty()) return false;
  foreach (int i,int count : list.packCounts)
  {
   if (count<5) continue;
   if (!Validate(list,"team US",0,false,i)) return false;
   break;
  }
  list.Choose(1);
  return list.matches.Count()==list.counts[1] && list.allWords==list.matches.Count();
 }
}
