This game tainer is doing "monet cheat", 
the address of the game top donload is: https://github.com/opentyrian/opentyrian?tab=readme-ov-file

pre-code step:
1.Opening it in winDBG, finiding the adress where the money\balance is.


Finding the credits offset in OpenTyrian:
This is how I found the credits offset for my trainer using WinDbg. The goal was to find the money value in memory without hardcoding an absolute address that could change every time the game starts.

1. Attach to the game
Start OpenTyrian and check how many credits you have.
Open WinDbg, go to File > Attach to process and select opentyrian.exe.


2. Find the credits in memory
I started with 10,000 credits. To search for this value, run:
!address -f:PAGE_READWRITE -c:"s -d %1 %2 0n10000"
PAGE_READWRITE selects readable and writable memory, s -d searches for a 4-byte value, and 0n tells WinDbg that the number is decimal.


3. Narrow down the results
Enter g to resume the game, buy something, then pause the game again using Break. My credits changed to 9550, so I searched again:
!address -f:PAGE_READWRITE -c:"s -d %1 %2 0n9550"
I got these two results:

Address: 0x0000009464BEBFB8, Value: 9550
Address: 0x00007FF65B2DBE60, Value: 9550

The first column is the address and the second is the value in hex (0x254e is 9550).

I changed my credits again, this time to 6550, and repeated the search:
!address -f:PAGE_READWRITE -c:"s -d %1 %2 0n6550"
Both addresses changed to the new value. To figure out which one to use, I checked where each address was located.

4. Find the address inside the game module
!address 0x0000009464bebfb8
!address 0x00007ff65b2dbe60
The first address was on the stack. The second belonged to opentyrian.exe itself (Usage: Image), so I used the second one.

The important parts of the output were:

Usage: Image
Base Address: 0x00007FF65B29F000
Allocation Base: 0x00007FF65B210000
Module Name: opentyrian


5. Calculate the offset
The offset is the credits address minus the module base address.
Use lm m opentyrian to check the module's start address.

In my case:
? 0x00007ff65b2dbe60 - 0x00007ff65b210000
Result:
Evaluate expression: 835168 = 00000000`000cbe60
My credits offset is 0xCBE60.

To check the value using the offset:
? dwo(opentyrian+0xCBE60)
This should return the current credits in decimal and hex.


6. Use the offset in the trainer
In TrainerTyrian.c:
const uintptr_t CREDITS_OFFSET = 0x000CBE60u;
uintptr_t creditsAddress = base + CREDITS_OFFSET;
