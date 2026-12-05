# AryaMenu — External C++ / ImGui

DLL خارجي بيتحقن في FiveM. بيعمل هوك على Present ويرسم ImGui شفاف،
وبيشتغل على الـ Lua state بتاع اللعبة مباشرة (مفيش Macho، مفيش DUI).

## Build
1. ثبّت Visual Studio 2022 مع "Desktop development with C++".
2. دوس دبل كليك على `build.bat`.
3. حط مفتاحك في `key.txt`.

## Run
1. افتح FiveM وادخل السيرفر.
2. شغّل `run.bat` كـ Administrator.
3. INSERT = فتح/قفل، END = إخراج الـ DLL.

## لو الـ Lua state مش بيتلقط
التاب Settings فيه Status بيوضح الحالة. لو "lua: NOT FOUND":
افتح `sigs.ini` جنب الـ DLL وحط باترنز محدثة، أو خلي `lua54.dll`
موجود (FiveM بيشيله أحيانًا بعد تحديثات). الـ features كلها معتمدة عليه.