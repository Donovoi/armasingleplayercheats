// Development-only. Use a disposable solo profile and a fresh scenario.
// -omegaBenchmark quick or full takes control of F8 and closes the test client.
modded class OK_Kit
{
 protected bool benchInit, benchRun, benchQuick;
 protected int benchCount, benchStart, benchPrev, benchWindow, benchSample, benchKitMS, benchSlow, benchPhase;
 protected int benchPage=-1;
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
    Show();
    PrintFormat("[OKTest] catalog %1",stock.items.Count());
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
    Show();
   }
   if (benchSample==EndWindow(16,33))
   {
    benchRun=false;
    Close();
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
