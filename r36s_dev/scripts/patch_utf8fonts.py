"""main.pak GOTY en otros idiomas (1.2.0.1093 ES/DE/FR/IT): las fuentes (data/*.txt) vienen en UTF-8 con BOM,
pero el motor usa caracteres de 1 byte (Windows-1252, como LawnStrings.txt de esas mismas versiones).
DescParser::LoadDescriptor lee el archivo entero y, si empieza con BOM, lo pasa a Windows-1252.
Sin esto: "Failed to load font: data/BrianneTod16.txt" al arrancar.
Uso: python patch_utf8fonts.py [raiz del proyecto]"""
import sys, os
ROOT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')
p = os.path.join(ROOT, 'SexyAppFramework/misc/DescParser.cpp')
s = open(p, encoding='utf-8').read()
if 'Utf8ToCp1252' in s:
    print('ya aplicado'); sys.exit(0)

def sub(old, new):
    global s
    assert s.count(old) == 1, old[:70]
    s = s.replace(old, new)

sub('#include "paklib/PakInterface.h"\n', '''#include "paklib/PakInterface.h"

// UTF-8 -> Windows-1252 (1 byte por caracter, como usa el motor). Lo que no existe en 1252 queda como '?'.
static std::string Utf8ToCp1252(const std::string& theIn)
{
	static const unsigned short k1252[32] = { // 0x80-0x9F
		0x20AC,0,0x201A,0x0192,0x201E,0x2026,0x2020,0x2021,0x02C6,0x2030,0x0160,0x2039,0x0152,0,0x017D,0,
		0,0x2018,0x2019,0x201C,0x201D,0x2022,0x2013,0x2014,0x02DC,0x2122,0x0161,0x203A,0x0153,0,0x017E,0x0178 };
	std::string aOut;
	size_t i = 0, n = theIn.size();
	while (i < n)
	{
		unsigned char c = theIn[i];
		unsigned int cp; int extra;
		if (c < 0x80) { aOut += (char)c; i++; continue; }
		else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }
		else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }
		else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; extra = 3; }
		else { aOut += (char)c; i++; continue; } // byte suelto: dejarlo como esta
		if (i + extra >= n) { aOut += '?'; break; } // secuencia cortada al final
		bool ok = true;
		for (int k = 1; k <= extra; k++)
		{
			unsigned char cc = theIn[i + k];
			if ((cc & 0xC0) != 0x80) { ok = false; break; }
			cp = (cp << 6) | (cc & 0x3F);
		}
		if (!ok) { aOut += (char)c; i++; continue; }
		i += extra + 1;
		if (cp < 0x100 && (cp < 0x80 || cp >= 0xA0)) { aOut += (char)cp; continue; }
		char aMapped = '?';
		for (int k = 0; k < 32; k++)
			if (k1252[k] == cp) { aMapped = (char)(0x80 + k); break; }
		aOut += aMapped;
	}
	return aOut;
}
''')

sub('''	PFILE *aStream = p_fopen(theFileName.c_str(),"r");
	if (aStream==NULL)
		return false;	

	char aBuffChar = 0;

	while (!p_feof(aStream))
	{''', '''	PFILE *aStream = p_fopen(theFileName.c_str(),"r");
	if (aStream==NULL)
		return false;
	// Leer todo; si viene en UTF-8 con BOM (paks GOTY en otros idiomas) pasarlo a Windows-1252
	std::string aData;
	{
		char aBuf[4096];
		size_t aRead;
		while ((aRead = p_fread(aBuf, 1, sizeof(aBuf), aStream)) > 0)
			aData.append(aBuf, aRead);
	}
	p_fclose(aStream);
	if (aData.size() >= 3 && (unsigned char)aData[0] == 0xEF && (unsigned char)aData[1] == 0xBB && (unsigned char)aData[2] == 0xBF)
		aData = Utf8ToCp1252(aData.substr(3));
	size_t aPos = 0;

	char aBuffChar = 0;

	while (aPos < aData.size())
	{''')

sub('''				aChar = p_fgetc(aStream);
				if (aChar==EOF)
					break;''', '''				if (aPos >= aData.size())
					break;
				aChar = (unsigned char)aData[aPos++];''')
# el p_fclose del final ya no hace falta (se cierra despues de leer)
CLOSE = '\tp_fclose(aStream);\n'
assert s.count(CLOSE) == 2
i = s.rfind(CLOSE); s = s[:i] + s[i + len(CLOSE):]
open(p, 'w', encoding='utf-8', newline='').write(s)
print('ok')
