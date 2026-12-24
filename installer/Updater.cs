using System;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Text.RegularExpressions;

// Promise-Updater: controlla l'ultima versione di Promise su GitHub, la scarica e la installa.
internal static class PromiseUpdater
{
    private const string Repo = "__REPO__";   // sostituito dal workflow con utente/repository
    private const string Asset = "Promise-VST3-Windows.zip";

    private static int Main(string[] args)
    {
        Console.Title = "Promise - aggiornamento";
        int code;
        try
        {
            code = Run(args);
        }
        catch (Exception ex)
        {
            Console.WriteLine();
            Console.WriteLine("Errore: " + ex.Message);
            code = 1;
        }
        Console.WriteLine();
        Console.Write("Premi Invio per chiudere...");
        Console.ReadLine();
        return code;
    }

    private static int Run(string[] args)
    {
        bool force = Array.IndexOf(args, "--force") >= 0;

        if (Process.GetProcessesByName("FL64").Length > 0 || Process.GetProcessesByName("FL").Length > 0)
        {
            Console.WriteLine("FL Studio e' aperto: chiudilo e rilancia questo programma.");
            return 1;
        }

        ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072;   // TLS 1.2

        string commit = null;
        string zipUrl = "https://github.com/" + Repo + "/releases/download/latest/" + Asset;

        Console.WriteLine("Controllo l'ultima versione di Promise...");
        try
        {
            using (var wc = new WebClient())
            {
                wc.Headers[HttpRequestHeader.UserAgent] = "Promise-Updater";
                string json = wc.DownloadString("https://api.github.com/repos/" + Repo + "/releases/tags/latest");
                Match m = Regex.Match(json, "commit ([0-9a-f]{40})");
                if (m.Success)
                    commit = m.Groups[1].Value;
            }
        }
        catch (WebException)
        {
            Console.WriteLine("(non riesco a leggere le informazioni sulla versione: scarico comunque l'ultima)");
        }

        string dataDir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonApplicationData), "ymMatyy", "Promise");
        string versionFile = Path.Combine(dataDir, "version.txt");
        string target = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonProgramFiles), "VST3", "Promise.vst3");

        if (!force && commit != null && File.Exists(versionFile) && Directory.Exists(target)
            && File.ReadAllText(versionFile).Trim() == commit)
        {
            Console.WriteLine("Promise e' gia' aggiornato all'ultima versione.");
            return 0;
        }

        string tmp = Path.Combine(Path.GetTempPath(), "promise-update-" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(tmp);
        try
        {
            string zip = Path.Combine(tmp, Asset);
            Console.WriteLine("Scarico la nuova versione...");
            try
            {
                using (var wc = new WebClient())
                {
                    wc.Headers[HttpRequestHeader.UserAgent] = "Promise-Updater";
                    wc.DownloadFile(zipUrl, zip);
                }
            }
            catch (WebException ex)
            {
                throw new Exception("non riesco a scaricare Promise da GitHub (" + ex.Message + "). Il repository e' pubblico e c'e' una Release?");
            }

            Console.WriteLine("Installo...");
            string extracted = Path.Combine(tmp, "x");
            ZipFile.ExtractToDirectory(zip, extracted);

            string source = null;
            foreach (string d in Directory.GetDirectories(extracted, "Promise.vst3", SearchOption.AllDirectories))
            {
                if (Directory.Exists(Path.Combine(d, "Contents")))
                {
                    source = d;
                    break;
                }
            }
            if (source == null)
                throw new Exception("Promise.vst3 non trovato nello zip scaricato.");

            if (Directory.Exists(target))
            {
                try
                {
                    Directory.Delete(target, true);
                }
                catch (Exception)
                {
                    throw new Exception("non riesco a sostituire la versione installata: chiudi FL Studio (e ogni programma che usa Promise) e riprova.");
                }
            }
            CopyDirectory(source, target);

            Directory.CreateDirectory(dataDir);
            if (commit != null)
                File.WriteAllText(versionFile, commit);

            Console.WriteLine("Fatto! Promise e' aggiornato" + (commit != null ? " (versione " + commit.Substring(0, 7) + ")" : "") + ".");
            Console.WriteLine("In FL Studio premi Options > Manage plugins > Find installed plugins se non lo vedi.");
            return 0;
        }
        finally
        {
            try { Directory.Delete(tmp, true); } catch (Exception) { }
        }
    }

    private static void CopyDirectory(string from, string to)
    {
        Directory.CreateDirectory(to);
        foreach (string f in Directory.GetFiles(from))
            File.Copy(f, Path.Combine(to, Path.GetFileName(f)), true);
        foreach (string d in Directory.GetDirectories(from))
            CopyDirectory(d, Path.Combine(to, Path.GetFileName(d)));
    }
}
