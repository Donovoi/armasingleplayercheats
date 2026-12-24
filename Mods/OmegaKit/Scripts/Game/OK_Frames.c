// Keep per-pack F8 costs distinct from coincident controller gaps.
class OK_FrameWork
{
 int checks,previews,peak=-1;
 string kind,item;
}

// Sample wall-clock intervals at the local controller. One line per two
// seconds. Tags describe observed activity, never per-addon CPU time.
class OK_Frames
{
 static const string PATH="$profile:OmegaFrames.txt";
 bool live,ready,recording;
 int fps,p95,peak,slow,totalDrops,windows,kitPeak,gpu,sim,render;
 string hudText,world;
 ref array<string> titles={},ids={},recent={},details={};
 ref array<int> longestTask={};
 protected string pendingID,lastTask,worstTask;
 ref array<int> activeCount={},dropCount={},highest={};
 ref array<string> playerMods={};
 protected ref map<string,int> lookup=new map<string,int>();
 protected ref array<string> sources={},active={},direct={};
 protected ref array<int> intervals={};
 protected int began,spanStart,prev,sampled,slowCount,kitTime,kitHigh,worst,limit;
 protected float baseline;
 protected bool valid;
 protected string session,run,asset,label,action,eventAsset,worstContext,worstAsset,previousAsset;
 protected ref array<string> nextTags={};
 protected vector pos,worstPos;
 protected IEntity lastVehicle,lastItem,lastCharacter;
 protected bool haveSources;
 protected int lastContext;
 protected ref map<string,ref OK_FrameWork> costs=new map<string,ref OK_FrameWork>();
 protected ref array<string> pendingIDs={},pendingKinds={},pendingItems={};
 protected ref array<int> pendingTime={};
 protected int maxTask=-1;

 // Timed work belongs to the following controller interval, even when
 // the current update just crossed a reporting boundary.
 void Work(string id,string kind,string item,int elapsed)
 {
  if (elapsed<0 || !lookup.Contains(id)) return;
  pendingIDs.Insert(id);
  pendingKinds.Insert(kind);
  pendingItems.Insert(item);
  pendingTime.Insert(elapsed);
  if (elapsed>maxTask)
  {
   maxTask=elapsed;
   if (elapsed>=8)
   {
    Event("F8 "+kind,item);
    pendingID=id;
   }
  }
 }

 protected void CommitWork(bool include)
 {
  if (include)
  {
   foreach (int i,string id : pendingIDs)
   {
    OK_FrameWork job=costs.Get(id);
    if (!job)
    {
     job=new OK_FrameWork();
     costs.Set(id,job);
    }
    if (pendingKinds[i]=="check") job.checks++;
    else
    {
     job.previews++;
     Tag(id);
    }
    if (pendingTime[i]<=job.peak) continue;
    job.peak=pendingTime[i];
    job.kind=pendingKinds[i];
    job.item=pendingItems[i];
    int idx=lookup.Get(id);
    if (idx>=0) longestTask[idx]=Math.Max(job.peak,longestTask[idx]);
   }
  }
  pendingIDs.Clear();
  pendingKinds.Clear();
  pendingItems.Clear();
  pendingTime.Clear();
  maxTask=-1;
 }

 protected string Safe(string value)
 {
  value.Replace("|"," ");
  value.Replace("\n"," ");
  value.Replace("\r"," ");
  if (value.Length()>112) value=value.Substring(0,112);
  return value;
 }

 protected void PlayerSources(ChimeraCharacter ch)
 {
  array<string> names={};
  Resolve(ch,names);
  int oldCount=playerMods.Count();
  foreach (string name : names)
  {
   int i;
   if (lookup.Find(name,i) && i>=0 && !playerMods.Contains(ids[i])) playerMods.Insert(ids[i]);
  }
  if (oldCount==playerMods.Count() || !recording) return;
  FileHandle f=FileIO.OpenFile(PATH,FileMode.APPEND);
  if (f)
  {
   f.WriteLine("C|"+string.Join(",",playerMods,true));
   f.Close();
  }
 }

 protected void Header()
 {
  FileHandle f=FileIO.OpenFile(PATH,FileMode.WRITE);
  recording=f!=null;
  if (!f) return;
  f.WriteLine("OKF1|"+session+"|"+run+"|"+world);
  foreach (int i,string id : ids)
   f.WriteLine("M|"+id+"|"+sources[i]+"|"+titles[i]);
  if (!playerMods.IsEmpty()) f.WriteLine("C|"+string.Join(",",playerMods,true));
  f.Close();
  limit=0;
 }

 protected void Start()
 {
  ready=true;
  System.GetCLIParam("omegaMemory",session);
  if (session.IsEmpty()) session="manual";
  session=Safe(session);
  began=System.GetTickCount();
  run=System.GetUnixTime().ToString()+"-"+began.ToString();
  world=Safe(FilePath.StripPath(GetGame().GetWorldFile()));
  array<string> loaded={};
  GameProject.GetLoadedAddons(loaded);
  foreach (string id : loaded)
  {
   if (GameProject.IsVanillaAddon(id) || ids.Contains(id)) continue;
   string code=GameProject.GetAddonID(id);
   string name=GameProject.GetAddonTitle(id);
   if (name.IsEmpty()) name=code;
   if (name.IsEmpty()) name=id;
   int i=ids.Insert(id);
   titles.Insert(Safe(name));
   sources.Insert(Safe(code));
   activeCount.Insert(0);
   dropCount.Insert(0);
   highest.Insert(0);
   longestTask.Insert(-1);
   lookup.Set(id,i);
   if (!code.IsEmpty())
   {
    if (lookup.Contains(code) && code!=id) lookup.Set(code,-1);
    else lookup.Set(code,i);
   }
  }
  Header();
  PrintFormat("[Omega Kit] Frame monitor %1 mounted add-ons, %2, recording %3",ids.Count(),world,recording);
 }

 protected void Tag(string id)
 {
  int i;
  if (!lookup.Find(id,i) || i<0) return;
  if (!active.Contains(ids[i])) active.Insert(ids[i]);
 }

 protected void Resolve(IEntity obj,array<string> result)
 {
  if (!obj || obj.IsDeleted()) return;
  EntityPrefabData data=obj.GetPrefabData();
  if (!data) return;
  BaseContainer config=data.GetPrefab();
  // Instance overrides can be unnamed. Stop at the first named prefab.
  for (int step=0;config && step<6;step++)
  {
   array<string> names={};
   config.GetSourceAddons(names);
   foreach (string code : names)
    if (!result.Contains(code)) result.Insert(code);
   if (!config.GetResourceName().IsEmpty()) break;
   config=config.GetAncestor();
  }
 }

 protected string ShortName(IEntity obj)
 {
  if (!obj || obj.IsDeleted() || !obj.GetPrefabData()) return "";
  ResourceName name=obj.GetPrefabData().GetPrefabName();
  return Safe(FilePath.StripPath(name.GetPath()));
 }

 // Observe only existing references. Never load a prefab to profile it.
 protected void Equipment(OK_Kit kit)
 {
  ChimeraCharacter ch=kit.player;
  IEntity car=kit.field.VehicleOf(ch);
  IEntity held=ch.GetCharacterController().GetCurrentItemInHands();
  if (!held && ch.GetWeaponManager() && ch.GetWeaponManager().GetCurrentWeapon())
   held=ch.GetWeaponManager().GetCurrentWeapon().GetOwner();
  if (!haveSources || car!=lastVehicle || held!=lastItem || lastCharacter!=ch || System.GetTickCount(lastContext)>4000)
  {
   lastContext=System.GetTickCount();
   haveSources=true;
   lastVehicle=car;
   lastItem=held;
   if (!lastCharacter || lastCharacter!=ch) PlayerSources(ch);
   lastCharacter=ch;
   direct.Clear();
   Resolve(held,direct);
   Resolve(car,direct);
   asset=ShortName(car);
   if (asset.IsEmpty()) asset=ShortName(held);
  }
  foreach (string code : direct) Tag(code);
 }

 void Page(OK_Stock stock)
 {
  int n=Math.Min(stock.matches.Count(),stock.first+9);
  for (int i=stock.first;i<n;i++)
   Catalog(stock,stock.matches[i]);
  if (!action.IsEmpty()) return;
  string name;
  if (stock.packs.names.IsIndexValid(stock.packFilter)) name=stock.packs.names[stock.packFilter];
  Event("F8 previews",name);
 }

 void Catalog(OK_Stock stock,int entry)
 {
  if (!stock || !stock.packIDs.IsIndexValid(entry)) return;
  int index=stock.packIDs[entry];
  if (stock.packs.ids.IsIndexValid(index) && !nextTags.Contains(stock.packs.ids[index])) nextTags.Insert(stock.packs.ids[index]);
 }

 void Event(string what,string item)
 {
  pendingID="";
  action=what;
  eventAsset=item;
 }

 void Spawned(IEntity entity,string item)
 {
  array<string> names={};
  Resolve(entity,names);
  foreach (string code : names) nextTags.Insert(code);
  Event("Spawn",item);
 }

 protected void Context(OK_Kit kit,int now)
 {
  if (!haveSources || System.GetTickCount(sampled)>=500 || now==spanStart)
  {
   sampled=now;
   Equipment(kit);
  }
  foreach (string code : nextTags) Tag(code);
  nextTags.Clear();
  lastTask=pendingID;
  pendingID="";
  CommitWork(true);
  previousAsset=asset;
  if (kit.open)
  {
   previousAsset="";
   Tag("OmegaKit");
  }
  if (!action.IsEmpty())
  {
   label=action;
   previousAsset=eventAsset;
   action="";
   eventAsset="";
   return;
  }
  if (kit.batch.Active()) label="Bulk add";
  else if (kit.open && kit.stock && kit.stock.Loading()) label="F8 indexing";
  else if (kit.open) label="F8";
  else if (kit.kitMap || kit.air.picking) label="Map";
  else if (kit.placement.site) label="Placement";
  else if (lastVehicle) label="Vehicle";
  else if (kit.air.request) label="Air support";
  else if (!kit.air.zones.IsEmpty()) label="Fallout";
  else label="Field";
 }

 void Pause()
 {
  valid=false;
  costs.Clear();
  pendingID="";
  lastTask="";
  worstTask="";
  CommitWork(false);
  haveSources=false;
  active.Clear();
  intervals.Clear();
  action="";
  nextTags.Clear();
  baseline=0;
  prev=0;
  kitHigh=0;
  slowCount=0;
  worst=0;
 }

 // Called after the kit update so the next interval can be paired with
 // the action, player location and kit cost that preceded it.
 void Sample(OK_Kit kit,int now)
 {
  int cost=System.GetTickCount(now);
  if (!ready) Start();
  if (!kit.player || !kit.player.GetCharacterController() || GetGame().GetMenuManager().IsAnyMenuOpen() || GetGame().GetMenuManager().IsAnyDialogOpen())
  {
   if (valid || !pendingIDs.IsEmpty() || !nextTags.IsEmpty() || !action.IsEmpty()) Pause();
   return;
  }
  int gap=now-prev;
  if (!valid || gap<0 || gap>5000)
  {
   if (valid) Pause();
   valid=true;
   spanStart=now;
   prev=now;
  }
  else
  {
   intervals.Insert(gap);
   if (gap>=50) slowCount++;
   if (gap>worst)
   {
    worst=gap;
    worstContext=label;
    worstPos=pos;
    worstAsset=previousAsset;
    worstTask=lastTask;
   }
   kitHigh=Math.Max(kitHigh,kitTime);
   if (now-spanStart>=2000 || intervals.Count()>=2048) Publish(kit,now);
  }
  kitTime=cost;
  pos=kit.player.GetOrigin();
  Context(kit,now);
  prev=now;
 }

 protected int Measure(float value)
 {
  if (value<=0 || value>10000) return 0;
  return Math.Round(value);
 }

 protected void Publish(OK_Kit kit,int now)
 {
  int span=now-spanStart;
  int frames=intervals.Count();
  intervals.Sort();
  p95=intervals[(frames*95-1)/100];
  peak=worst;
  slow=slowCount;
  kitPeak=kitHigh;
  fps=Measure(System.GetFPS());
  ProfileData info=System.GetProfileData();
  if (info)
  {
   gpu=Measure(info.GPUTimeMs);
   sim=Measure(info.SimulationTimeMs);
   render=Measure(info.RenderTimeMs);
  }
  float avg=span*1.0/frames;
  if (baseline<=0) baseline=Math.Max(1,intervals[frames/2]);
  // Separate isolated stalls from a sustained fall in update rate.
  bool drop=peak>=100 || (p95>=50 && p95>=baseline*1.6) || (avg>=baseline*1.35 && avg>=baseline+5);
  baseline=baseline*0.85+0.15*Math.Min(avg,baseline*1.5);
  int t=System.GetTickCount(began)/1000;
  int x=Math.Round(worstPos[0]);
  int z=Math.Round(worstPos[2]);
  int flag=0;
  if (drop)
  {
   flag=1;
   totalDrops++;
   if (recent.Count()>=12)
   {
    recent.RemoveOrdered(0);
    details.RemoveOrdered(0);
   }
   details.Insert(worstAsset);
   recent.Insert(string.Format("%1s   %2 ms   %3   %4 / %5",t,peak,worstContext,x,z));
  }
  windows++;
  if (!worstTask.IsEmpty()) Tag(worstTask);
  worstTask="";
  foreach (string id : active)
  {
   int i=ids.Find(id);
   if (i<0) continue;
   activeCount[i]=activeCount[i]+1;
   if (drop) dropCount[i]=dropCount[i]+1;
   highest[i]=Math.Max(highest[i],peak);
  }
  hudText=string.Format("%1 FPS    /    P95 %2 ms    /    Peak %3 ms",fps,p95,peak);
  if (fps<=0) hudText=string.Format("P95 %1 ms    /    Peak %2 ms",p95,peak);
  if (recording)
  {
   if (limit>=3600) Header();
   FileHandle f=FileIO.OpenFile(PATH,FileMode.APPEND);
   if (f)
   {
    int ram;
    if (kit.memory.online) ram=kit.memory.privateMiB;
    string line=string.Format("W|%1|%2|%3|%4|%5|%6|%7|%8|%9",t,span,frames,fps,p95,peak,slow,x,z);
    line+="|"+Safe(worstContext)+"|"+Safe(worstAsset)+"|"+string.Join(",",active,true);
    line+=string.Format("|%1|%2|%3|%4|%5|%6",ram,kitPeak,gpu,sim,render,flag);
    foreach (string key, OK_FrameWork op : costs)
     f.WriteLine(string.Format("T|%1|%2|%3|%4|%5|%6",key,op.checks,op.previews,op.peak,op.kind,Safe(op.item)));
    f.WriteLine(line);
    f.Close();
    limit++;
   }
   else recording=false;
  }
  costs.Clear();
  kit.panel.RefreshFrames(this);
  spanStart=now;
  slowCount=0;
  worst=0;
  kitHigh=0;
  intervals.Clear();
  active.Clear();
 }
}
