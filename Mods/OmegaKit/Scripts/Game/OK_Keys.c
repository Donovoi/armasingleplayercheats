class OK_Keys
{
 protected ref array<KeyCode> letters = {
  KeyCode.KC_A, KeyCode.KC_B, KeyCode.KC_C, KeyCode.KC_D, KeyCode.KC_E, KeyCode.KC_F,
  KeyCode.KC_G, KeyCode.KC_H, KeyCode.KC_I, KeyCode.KC_J, KeyCode.KC_K, KeyCode.KC_L,
  KeyCode.KC_M, KeyCode.KC_N, KeyCode.KC_O, KeyCode.KC_P, KeyCode.KC_Q, KeyCode.KC_R,
  KeyCode.KC_S, KeyCode.KC_T, KeyCode.KC_U, KeyCode.KC_V, KeyCode.KC_W, KeyCode.KC_X,
  KeyCode.KC_Y, KeyCode.KC_Z, KeyCode.KC_0, KeyCode.KC_1, KeyCode.KC_2, KeyCode.KC_3,
  KeyCode.KC_4, KeyCode.KC_5, KeyCode.KC_6, KeyCode.KC_7, KeyCode.KC_8, KeyCode.KC_9,
  KeyCode.KC_SPACE, KeyCode.KC_MINUS, KeyCode.KC_PERIOD
 };
 protected ref array<KeyCode> controls = {
  KeyCode.KC_F1, KeyCode.KC_F2, KeyCode.KC_F3, KeyCode.KC_F4, KeyCode.KC_F5,
  KeyCode.KC_LEFT, KeyCode.KC_RIGHT, KeyCode.KC_UP, KeyCode.KC_DOWN, KeyCode.KC_PRIOR,
  KeyCode.KC_NEXT, KeyCode.KC_BACK, KeyCode.KC_DELETE, KeyCode.KC_RETURN, KeyCode.KC_TAB,
  KeyCode.KC_ESCAPE, KeyCode.KC_NUMPADENTER
 };
 protected ref map<int,string> bindings = new map<int,string>();
 protected bool hasBindings;
 protected ref set<int> held = new set<int>();
 protected const string ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -.";

 void OK_Keys()
 {
  array<string> keyStack = {};
  array<BaseContainer> filters = {};
  hasBindings = GetGame().GetInputManager().GetActionKeybinding("OK_F8",keyStack,filters);
  if (hasBindings) Print("[Omega Kit] Native key bindings loaded.");
  else Print("[Omega Kit] Fallback key controls enabled.");
  bindings.Insert(KeyCode.KC_HOME, "OK_HOME");
  bindings.Insert(KeyCode.KC_F6, "OK_F6");
  bindings.Insert(KeyCode.KC_F7, "OK_F7");
  bindings.Insert(KeyCode.KC_F9, "OK_F9");
  bindings.Insert(KeyCode.KC_A, "OK_A");
  bindings.Insert(KeyCode.KC_B, "OK_B");
  bindings.Insert(KeyCode.KC_C, "OK_C");
  bindings.Insert(KeyCode.KC_D, "OK_D");
  bindings.Insert(KeyCode.KC_E, "OK_E");
  bindings.Insert(KeyCode.KC_F, "OK_F");
  bindings.Insert(KeyCode.KC_G, "OK_G");
  bindings.Insert(KeyCode.KC_H, "OK_H");
  bindings.Insert(KeyCode.KC_I, "OK_I");
  bindings.Insert(KeyCode.KC_J, "OK_J");
  bindings.Insert(KeyCode.KC_K, "OK_K");
  bindings.Insert(KeyCode.KC_L, "OK_L");
  bindings.Insert(KeyCode.KC_M, "OK_M");
  bindings.Insert(KeyCode.KC_N, "OK_N");
  bindings.Insert(KeyCode.KC_O, "OK_O");
  bindings.Insert(KeyCode.KC_P, "OK_P");
  bindings.Insert(KeyCode.KC_Q, "OK_Q");
  bindings.Insert(KeyCode.KC_R, "OK_R");
  bindings.Insert(KeyCode.KC_S, "OK_S");
  bindings.Insert(KeyCode.KC_T, "OK_T");
  bindings.Insert(KeyCode.KC_U, "OK_U");
  bindings.Insert(KeyCode.KC_V, "OK_V");
  bindings.Insert(KeyCode.KC_W, "OK_W");
  bindings.Insert(KeyCode.KC_X, "OK_X");
  bindings.Insert(KeyCode.KC_Y, "OK_Y");
  bindings.Insert(KeyCode.KC_Z, "OK_Z");
  bindings.Insert(KeyCode.KC_0, "OK_0");
  bindings.Insert(KeyCode.KC_1, "OK_1");
  bindings.Insert(KeyCode.KC_2, "OK_2");
  bindings.Insert(KeyCode.KC_3, "OK_3");
  bindings.Insert(KeyCode.KC_4, "OK_4");
  bindings.Insert(KeyCode.KC_5, "OK_5");
  bindings.Insert(KeyCode.KC_6, "OK_6");
  bindings.Insert(KeyCode.KC_7, "OK_7");
  bindings.Insert(KeyCode.KC_8, "OK_8");
  bindings.Insert(KeyCode.KC_9, "OK_9");
  bindings.Insert(KeyCode.KC_SPACE, "OK_SPACE");
  bindings.Insert(KeyCode.KC_MINUS, "OK_MINUS");
  bindings.Insert(KeyCode.KC_PERIOD, "OK_PERIOD");
  bindings.Insert(KeyCode.KC_F1, "OK_F1");
  bindings.Insert(KeyCode.KC_F2, "OK_F2");
  bindings.Insert(KeyCode.KC_F3, "OK_F3");
  bindings.Insert(KeyCode.KC_F4, "OK_F4");
  bindings.Insert(KeyCode.KC_F5, "OK_F5");
  bindings.Insert(KeyCode.KC_LEFT, "OK_LEFT");
  bindings.Insert(KeyCode.KC_RIGHT, "OK_RIGHT");
  bindings.Insert(KeyCode.KC_UP, "OK_UP");
  bindings.Insert(KeyCode.KC_DOWN, "OK_DOWN");
  bindings.Insert(KeyCode.KC_PRIOR, "OK_PRIOR");
  bindings.Insert(KeyCode.KC_NEXT, "OK_NEXT");
  bindings.Insert(KeyCode.KC_BACK, "OK_BACK");
  bindings.Insert(KeyCode.KC_DELETE, "OK_DELETE");
  bindings.Insert(KeyCode.KC_RETURN, "OK_RETURN");
  bindings.Insert(KeyCode.KC_TAB, "OK_TAB");
  bindings.Insert(KeyCode.KC_ESCAPE, "OK_ESCAPE");
  bindings.Insert(KeyCode.KC_NUMPADENTER, "OK_NUMPADENTER");
  bindings.Insert(KeyCode.KC_F8, "OK_F8");
  bindings.Insert(KeyCode.KC_INSERT, "OK_INSERT");
 }

 void Reset()
 {
  if (hasBindings) return;
  foreach (KeyCode letter : letters) Flush(letter);
  foreach (KeyCode control : controls) Flush(control);
 }

 protected void Flush(KeyCode key)
 {
  held.RemoveItem(key);
  if ((Debug.KeyState(key) & 32768) != 0) held.Insert(key);
  Debug.ClearKey(key);
 }

 bool Toggle()
 {
  if (hasBindings) GetGame().GetInputManager().ActivateContext("OK_ToggleContext");
  bool primary = Press(KeyCode.KC_F8);
  bool secondary = Press(KeyCode.KC_INSERT);
  return primary || secondary;
 }

 bool Press(KeyCode key)
 {
  if (hasBindings)
  {
   bool pressed = GetGame().GetInputManager().GetActionTriggered(bindings.Get(key));
   if (!pressed)
   {
    if (held.Contains(key)) held.RemoveItem(key);
    return false;
   }
   if (held.Contains(key)) return false;
   held.Insert(key);
   return true;
  }
  int state = Debug.KeyState(key);
  bool down = (state & 32768) != 0;
  bool edge = (state & 32767) != 0;
  if (edge) Debug.ClearKey(key);
  bool wasDown = held.Contains(key);
  if (down && !wasDown) held.Insert(key);
  if (!down && wasDown) held.RemoveItem(key);
  return !wasDown && (edge || down);
 }

 void Handle(OK_Kit kit)
 {
  if (hasBindings) GetGame().GetInputManager().ActivateContext("OK_MenuContext");
  OK_Stock list = kit.stock;
  if (kit.panel.ShowingInfo()) {kit.panel.InfoKeys(kit,this);return;}
  if (kit.assigning)
  {
   if (Press(KeyCode.KC_ESCAPE))
   {
    kit.assigning=false;
    kit.panel.Draw(kit);
    return;
   }
   int button=kit.lockOn.ReadMouse();
   // Do not bind the click that opened this prompt.
   if (button<0) kit.ready=true;
   else if (kit.ready)
   {
    kit.assigning=false;
    kit.panel.ResetMouse();
    kit.BindButton(button);
   }
   return;
  }
  if (Press(KeyCode.KC_ESCAPE))
  {
   kit.Close();
   return;
  }
  for (int i = 0; i < 5; i++)
  {
   if (Press(controls[i])) kit.Command(i + 1);
  }

  bool refresh = true;
  if (Press(KeyCode.KC_LEFT)) list.Switch(-1);
  else if (Press(KeyCode.KC_RIGHT)) list.Switch(1);
  else if (Press(KeyCode.KC_UP)) list.Move(-1);
  else if (Press(KeyCode.KC_DOWN)) list.Move(1);
  else if (Press(KeyCode.KC_PRIOR)) list.Move(-9);
  else if (Press(KeyCode.KC_NEXT)) list.Move(9);
  else if (Press(KeyCode.KC_DELETE))
  {
   list.packFilter=-1;
   list.query = "";
   list.Filter();
  }
  else if (Press(KeyCode.KC_BACK))
  {
   if (!list.query.IsEmpty()) list.query = list.query.Substring(0, list.query.Length() - 1);
   list.Filter();
  }
  else refresh = false;
  foreach (int k, KeyCode code : letters)
  {
   if (Press(code) && list.query.Length() < 40)
   {
    string character=ALPHABET.Substring(k,1);
    if (character==" " && (list.query.IsEmpty() || list.query.EndsWith(" "))) continue;
    list.query += character;
    list.Filter();
    refresh = true;
   }
  }
  if (refresh)
  {
   kit.panel.CancelClick();
   kit.messageTime = 0;
   kit.panel.Draw(kit);
  }
  kit.panel.Pointer(kit);
  if (!kit.open || kit.panel.ShowingInfo()) return;
  if (Press(KeyCode.KC_RETURN) || Press(KeyCode.KC_NUMPADENTER)) kit.Spawn(false);
  else if (Press(KeyCode.KC_TAB)) kit.Spawn(true);
 }
}
