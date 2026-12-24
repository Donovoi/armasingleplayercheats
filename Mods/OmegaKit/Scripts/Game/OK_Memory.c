// The launcher supplies one per-process snapshot. No process addresses or
// gameplay data cross this boundary. A high reading alone isn't a leak.
class OK_Memory
{
 bool live,online;
 int level,privateMiB,resident,available,headroom,engine,gain,seconds;
 string previous,hudText,status;
 int trims,expired;
 protected bool started;
 protected string session,path;
 protected int sampled,received,sequence,maintained,lastTrim,startTime;
 protected ref array<int> history={};
 protected int recovering;

 protected bool Digits(string value,int minimum,int maximum)
 {
  if (value.Length()<minimum || value.Length()>maximum) return false;
  for (int i=0;i<value.Length();i++)
   if ("0123456789".IndexOf(value.Substring(i,1))<0) return false;
  return true;
 }

 protected bool Read(string file,bool incident,array<string> fields)
 {
  if (file.IsEmpty() || !FileIO.FileExists(file)) return false;
  FileHandle f=FileIO.OpenFile(file,FileMode.READ);
  if (!f) return false;
  string line;
  f.ReadLine(line);
  f.Close();
  if (line.Length()>200) return false;
  line.TrimInPlace();
  line.Split("|",fields,false);
  if (incident)
  {
   if (fields.Count()!=11 || !Digits(fields[10],14,14)) return false;
  }
  else if (fields.Count()!=10 || fields[1]!=session) return false;
  if (fields[0]!="1" || !Digits(fields[1],8,16)) return false;
  for (int i=2;i<=9;i++)
   if (!Digits(fields[i],1,9)) return false;
  return fields[7].ToInt()<=3 && fields[2].ToInt()>0 && fields[3].ToInt()>0;
 }

 protected string Label(int value)
 {
  if (value==3) return "Low system commit";
  if (value==2) return "Possible leak";
  if (value==1) return "Sustained growth";
  return "Monitoring";
 }

 protected void Begin()
 {
  started=true;
  startTime=System.GetTickCount();
  maintained=startTime;
  if (System.GetCLIParam("omegaMemory",session) && Digits(session,8,16))
   path="$profile:OmegaMemory-"+session+".txt";
  array<string> last={};
  if (Read("$profile:OmegaMemoryLast.txt",true,last) && last[7].ToInt()>0)
  {
   string stamp=last[10];
   previous=stamp.Substring(0,4)+"-"+stamp.Substring(4,2)+"-"+stamp.Substring(6,2)+" "+stamp.Substring(8,2)+":"+stamp.Substring(10,2)+" UTC   /   "+Label(last[7].ToInt());
  }
 }

 protected void Maintain(OK_Kit kit,bool trim)
 {
  maintained=System.GetTickCount();
  expired+=OK_Support.Prune(trim);
  expired+=kit.orders.Prune(trim);
 }

 void Clean(OK_Kit kit)
 {
  if (!kit.Local()) return;
  lastTrim=System.GetTickCount();
  trims++;
  Maintain(kit,true);
  if (kit.stock) kit.stock.Trim();
  kit.panel.DropPreviews();
  PrintFormat("[Omega Kit] Memory trim %1, expired registry entries total %2",trims,expired);
 }

 // Engine-only installations cannot observe Windows commit or shutdown.
 // Start a fresh baseline after a pause or source change.
 protected void Fallback(int gap)
 {
  if (online || gap>4000 || engine<=0 || System.GetTickCount(startTime)<45000)
  {
   history.Clear();
   level=0;
   recovering=0;
  }
  online=false;
  gain=0;
  seconds=0;
  if (engine<=0) return;
  history.Insert(engine);
  if (history.Count()>7) history.RemoveOrdered(0);
  gain=Math.Max(0,engine-history[0]);
  seconds=(history.Count()-1)*2;
  if (history.Count()<7) return;
  int rising;
  for (int i=1;i<7;i++)
   if (history[i]-history[i-1]>=32) rising++;
  if (gain>=1024 && rising>=5)
  {
   level=2;
   recovering=0;
  }
  else if (level>0 && ++recovering>=3) level=0;
 }

 bool ShowHud()
 {
  return level>0 || live;
 }

 string Trend()
 {
  if (level==3) return headroom.ToString()+" MiB commit left";
  if (!online && engine<=0) return "Use the standard kit launcher";
  if (seconds==0) return "Sampling...";
  if (gain==0) return "No net growth in "+seconds.ToString()+" s";
  return string.Format("+%1 MiB in %2 s",gain,seconds);
 }

 void Update(OK_Kit kit)
 {
  int gap=System.GetTickCount(sampled);
  if (started && gap<2000) return;
  if (!started) Begin();
  sampled=System.GetTickCount();
  if (System.GetTickCount(maintained)>=30000) Maintain(kit,false);
  int before=level;
  engine=Math.Round(System.MemoryAllocationKB()/1024.0);
  array<string> row={};
  if (Read(path,false,row) && row[2].ToInt()>sequence)
  {
   received=sampled;
   online=true;
   sequence=row[2].ToInt();
   privateMiB=row[3].ToInt();
   resident=row[4].ToInt();
   available=row[5].ToInt();
   headroom=row[6].ToInt();
   level=row[7].ToInt();
   gain=row[8].ToInt();
   seconds=row[9].ToInt();
  }
  else if (!online || System.GetTickCount(received)>=8000) Fallback(gap);

  status=Label(level);
  hudText=string.Format("Arma  %1 MiB    /    RAM free  %2 MiB",privateMiB,available);
  if (!online)
  {
   hudText="Engine only    /    "+engine.ToString()+" MiB";
   if (engine<=0) hudText="No memory counters";
   if (!level) status=hudText;
  }
  if (level>0)
  {
   hudText=status+"    /    "+Trend()+"    /    F8";
   if (level==3) hudText=Trend()+"    /    Save now    /    F8";
  }
  kit.panel.previewsPaused=level>0;
  if (before!=level)
  {
   PrintFormat("[Omega Kit] Memory %1 | %2 | engine %3 MiB",level,hudText,engine);
   if (level>before && (!trims || System.GetTickCount(lastTrim)>=60000)) Clean(kit);
  }
  // Only a change in preview policy rebuilds the cards. Ordinary samples
  // update text in place without spawning more preview entities.
  if (kit.open && (before==0)!=(level==0)) kit.panel.Draw(kit);
  else kit.panel.RefreshMemory(this);
 }
}
