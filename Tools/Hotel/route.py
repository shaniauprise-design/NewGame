"""Night Service joinery schedule. All dimensions and centers are Unreal centimeters."""
from pathlib import Path

# Linear RGB reflectance, roughness, metallic, surface pattern.
FINISH = {
    "Walnut": ((.115,.048,.022), .42, 0, "wood"),
    "DarkOak": ((.044,.024,.016), .49, 0, "wood"),
    "Limestone": ((.43,.38,.31), .59, 0, "stone"),
    "Pietra": ((.083,.091,.088), .29, 0, "stone"),
    "Bronze": ((.43,.27,.14), .30, 1, "metal"),
    "LiftSteel": ((.48,.43,.36), .33, 1, "metal"),
    "Carpet": ((.115,.042,.034), .91, 0, "weave"),
    "WoolBorder": ((.26,.17,.085), .88, 0, "weave"),
    "Enamel": ((.048,.095,.088), .38, 0, "paint"),
    "Linen": ((.71,.56,.36), .72, 0, "lamp"),
    "Plaster": ((.57,.50,.40), .81, 0, "paint"),
}
parts = []
lamps = []

def box(mat,x,y,z,w,d,h):
    parts.append((mat,(x,y,z),(w,d,h)))

def sconce(x,y,z):
    box("Bronze",x,y,z,18,4,39)
    box("Bronze",x,y-6,z-13,9,12,4)
    box("Linen",x,y-12,z+2,13,10,27)
    for dz in (-12,16):
        box("Bronze",x,y-12,z+dz,14,11,1)
    lamps.append(((x,y-25,z+2),315,2750,440))

def door(x,y,floor,exit_door=False):
    z=floor
    box("DarkOak",x,y,z+111,114,5,222)
    box("Enamel" if exit_door else "Walnut",x,y-3,z+106,91,3,211)
    for dx in (-51,51):
        box("Bronze",x+dx,y-3,z+110,2,2,220)
    for height in (36,112,177):
        box("DarkOak",x,y-5,z+height,70,1,1)
    box("Bronze",x+32,y-6,z+98,5,2,23)
    box("Bronze",x+27,y-9,z+99,15,4,2)
    box("Pietra",x,y-8,z+1,112,27,2)

def bank(x,floor):
    y=450
    box("Pietra",x,y,floor+130,250,9,260)
    for dx in (-45.5,45.5):
        box("LiftSteel",x+dx,y-6,floor+107,90,3,214)
        for trim in (-30,30):
            box("Bronze",x+dx+trim,y-8,floor+107,1,1,207)
    for dx in (-97,97):
        box("Bronze",x+dx,y-8,floor+111,8,9,222)
    box("Bronze",x,y-8,floor+220,202,9,6)
    box("DarkOak",x,y-7,floor+239,66,3,17)
    for i in range(5):
        box("Linen" if i==2 else "Bronze",x+(i-2)*10,y-10,floor+239,3,1,6)
    box("Bronze",x,y-16,floor+1.4,200,26,2)
    # Freestanding bronze pedestal puts the call plate at the original RPC station.
    box("Pietra",x,334,floor+3,33,25,6)
    box("DarkOak",x,335,floor+61,19,7,114)
    box("Bronze",x,334,floor+127,19,8,1.2)
    sconce(x+115,y-6,floor+169)

for floor, lift in ((0,-850),(360,-390)):
    bank(lift,floor)
    # North wall bays, toe kicks, picture rails and alternating room entrances.
    for bay in range(10):
        x=-1035+bay*225
        box("Walnut",x,749,floor+113,222,12,226)
        box("Limestone",x,749,floor+266,222,12,79)
        box("Pietra",x,739,floor+9,224,9,18)
        box("Bronze",x,741,floor+222,224,5,2)
        box("DarkOak",x-111,740,floor+120,4,6,206)
        if bay in (1,4,7,9):
            door(x,736,floor, floor==360 and bay==7)
        if bay in (0,3,6,8):
            sconce(x+69,738,floor+169)
    for y in (87,305):
        box("WoolBorder",-237,y,floor+.65,1750,4,.4)
    box("Carpet",-237,196,floor+.3,1750,229,.5)
    # Return at the upper stair opening is clear of treads and guard.
    box("Pietra",-235,441,floor+.4,1765,250,.6)
    for i in range(13):
        box("Limestone",-1080+i*140,441,floor+.8,.7,250,.2)
    for x in (-920,-440,40,520):
        box("Bronze",x,196,floor+303,52,52,3)
        box("Linen",x,196,floor+300,44,44,3)
        lamps.append(((x,196,floor+288),550,3200,580))
    box("Plaster",-255,0,floor+309,1890,1596,2)
# Key on the concierge desk and a fitted plate at extraction.
box("Walnut",-270,-375,45,124,56,90)
box("Pietra",-270,-375,92,132,60,4)
box("Bronze",-270,-375,95,9,5,.4)
box("Bronze",-318,-358,96,14,12,3)
box("Bronze",-318,-358,109,3,3,26)
box("Linen",-318,-358,131,20,15,22)
lamps.append(((-318,-372,130),240,2850,360))
box("Plaster",945,0,670,510,1596,3)
box("DarkOak",520,565,418,19,7,116)
box("Enamel",520,722,510,54,3,15)

def listening_room():
    # Twin passages around a full-height acoustic screen. Open sightlines at both ends.
    for side in (-1, 1):
        for i in range(19):
            x=-844+20*i
            box("DarkOak",x,-275+side*10,507,15,4,284)
            box("Bronze",x+8,-275+side*12,507,1,2,284)
    box("Carpet",-646,-510,360.5,886,446,.8)
    for y in (-716,-303):
        for inset in (0,7):
            box("WoolBorder",-646,y+(inset if y<-500 else -inset),361,843,2,.2)
    # Full-height back bar with a central valve radio and illuminated brass dial.
    for i in range(7):
        x=-950+i*100
        box("Walnut",x,-752,512,98,12,295)
        box("Bronze",x+49,-745,510,1,3,292)
    box("DarkOak",-650,-693,408,270,90,96)
    box("Pietra",-650,-691,457,276,95,3)
    for i in range(6):
        x=-762+45*i
        box("Walnut",x,-646,409,43,3,80)
        box("Bronze",x,-643,431,19,3,1.5)
    box("DarkOak",-650,-675,485,104,55,53)
    box("Bronze",-650,-646,485,98,4,46)
    box("Enamel",-650,-643,485,94,3,43)
    for dx in (-32,32):
        for i in range(9):
            box("Bronze",-650+dx,-640,468+i*4,23,2,1.2)
    box("Linen",-650,-640,495,32,2,5)
    for dx in (-11,11):
        box("Bronze",-650+dx,-638,474,6,5,6)
    # Deep-green upholstered window seat with piping and a recessed toe kick.
    for i in range(4):
        y=-667+i*84
        box("DarkOak",-1082,y,380,126,82,35)
        box("Enamel",-1076,y,404,118,83,18)
        box("Enamel",-1125,y,441,23,83,72)
        box("Bronze",-1016,y,408,1,82,1)
    for x in (-910,-390):
        box("Bronze",x,-724,537,14,43,4)
        box("Linen",x,-697,540,23,20,38)
        for z in (520,560):
            box("Bronze",x,-697,z,25,22,2)
        lamps.append(((x,-672,540),410,2650,370))
    box("Bronze",-650,-697,658,128,38,5)
    box("Linen",-650,-697,654,117,31,3)
    lamps.append(((-650,-663,640),345,3050,320))

listening_room()

def vec(v):
    return "FVector("+", ".join(str(n) for n in v)+")"

def header():
    lines=["// Generated by Tools/Hotel/route.py. Coordinates are centimeters.",
           "#pragma once", '#include "CoreMinimal.h"', "namespace HotelFinish {",
           "struct FPiece { int32 Finish; FVector Center, Size; };",
           "struct FPractical { FVector Center; float Lumens, Kelvin, Radius; };",
           "inline const TCHAR* const Names[] = {" + ", ".join('TEXT(\"'+k+'\")' for k in FINISH)+"};",
           "inline const FPiece Pieces[] = {"]
    for name,pos,size in parts:
        lines.append("    {"+str(list(FINISH).index(name))+", "+vec(pos)+", "+vec(size)+"},")
    lines.extend(["};","inline const FPractical Lights[] = {"])
    for pos,lum,k,r in lamps:
        lines.append("    {"+vec(pos)+f", {lum}, {k}, {r}"+"},")
    return "\n".join(lines+["};","}",""])

if __name__=="__main__":
    dest=Path(__file__).resolve().parents[2]/"Source/StealTheNoise/HotelFinish.generated.inl"
    dest.write_text(header(),encoding="utf-8")
