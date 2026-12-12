from macro_runtime import client

def macro(text):
    prompt = f"Übersetze diesen Sanskrit-Satz wörtlich und sinngemäß ins Deutsche:\n{text}"

    prompt = f"""
    Analysiere den folgenden Sanskrit-Text.

    1. Zerlege Sandhi-Verbindungen, soweit möglich.
    2. Gib die einzelnen Wörter in Devanagari und IAST an.
    3. Bestimme ihre grammatische Form.
    4. Gib eine möglichst wörtliche deutsche Übersetzung.
    5. Gib eine sinngemäße, flüssige deutsche Übersetzung.
    6. Erläutere interessante grammatische Besonderheiten.

    Wenn eine Analyse unsicher ist, kennzeichne dies.
    Erfinde keine Wortformen.

    Sanskrit-Text:
    {text}
    """

    prompt = f"""
    Vervollständige folgendes Glossar.
    
    Für jede Zeile die mit einem : anfängt:
    1. Ermittle ein Sanskritwort, mit folgenden Eigenschaften
    1.1 dessen IAST Transliteration ohne diakritische Zeichen geschrieben gleich dem ersten Wort in der Zeile ist.
    1.2 dessen Bedeutung mit dem in den folgenden deutschen Wörtern angegebenen Sinn zusammenpasst.
    1.3 Wenn das Wort mit m endet wie फलम् dann schreibe फलं mit Anusvara.
    
    Bilde dann eine neue Zeile mit dem Sanskrit-Wort in Devanagari am Anfang, dann : dann die korrekte IAST Transliteration
    des Sanskrit-Wortes, dann ohne Änderung die in der Originalzeile stehenden deutschen Glossen, alles in einer Zeile.
    Diese Zeile tritt an die Stelle der Eingabezeile.
    
    Sanskrit-Text:
    {text}
    """




    response = client.models.generate_content(
        model="gemini-3.5-flash",
        contents=prompt,
        )

    return (text + "\n" + response.text)
