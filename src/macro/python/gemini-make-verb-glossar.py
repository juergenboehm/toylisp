from macro_runtime import client

def macro(text):

    prompt = f"""
    Vervollständige folgendes Glossar.
    
    Für jede Zeile die mit einem : anfängt:
    Diese Zeile beschreibt ein Sanskritverb.
    Text zwischen : und schließender ) enthält die IAST Umschrift des Verbs, sowie
    in Klammern seiner Verbklasse als römische Ziffer
    der 3. Person Singular Präsens und dann eventuell des Partizips der Vergangenheit.
    Ein / zeigt an, daß ab hier die Verbwurzel beginnt.    
    Anschließend folgen die Bedeutungen in Deutsch.
    Erzeuge für jede solche Zeile eine einzige neue Zeile mit
    Verb in Sanskrit in Devanagari (ohne / für die Wurzel) dann 
    ( 3. Person Singular Präsens in Sanskrit in Devanagari - Partizip der Vergangenheit in Sanskrit in Devanagari )
    dann
    Verb in Sanskrit in IAST mit / als Wurzelabtrennung wie in der Vorgabe dann 
    (Verbklasse als römische Ziffer 3. Person Singular Präsens in Sanskrit in IAST - Partizip der Vergangenheit in Sanskrit in IAST mit angehängtem - )
    dann
    deutsche Bedeutungen wie in der Vorgabezeile.
    
    Sanskrit-Text:
    {text}
    """




    response = client.models.generate_content(
        model="gemini-3.5-flash",
        contents=prompt,
    )

    return (text + "\n" + response.text)
