using System;
using System.IO;
using System.Reflection;
using UnrealBuildTool;

public class PurrFanity : ModuleRules
{
    // Oldest Core this plugin works with
    private const string CoreRequired = "0.5.0";
    private const string CoreUrl = "https://github.com/s1ckboii/PurrFanity-Core/archive/refs/heads/";

    // Set to a PurrFanity-Core folder to use that instead of downloading, for working on Core
    private const string LocalCoreVariable = "PURRFANITY_CORE";

    public PurrFanity(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "DeveloperSettings" });
        PrivateDependencyModuleNames.Add("Projects");

        string core = Path.Combine(PluginDirectory, "Core");

        PullCore(core, CoreBranch(PluginDirectory));

        PrivateIncludePaths.Add(Path.Combine(core, "Source"));

        // The word lists go into packaged games next to the plugin, your own ones next to the project
        AddLists(Path.Combine(core, "WordLists"));

        if (Target.ProjectFile != null)
            AddLists(Path.Combine(Target.ProjectFile.Directory.FullName, "PurrFanity", "WordLists"));
    }

    private void AddLists(string folder)
    {
        if (!Directory.Exists(folder))
            return;

        foreach (string file in Directory.GetFiles(folder, "*.txt", SearchOption.AllDirectories))
            RuntimeDependencies.Add(file, StagedFileType.UFS);
    }

    // Core comes from the branch this plugin is on: dev gets dev, anything else release.
    // Downloaded as a ZIP there's no .git, so that's release too
    private static string CoreBranch(string plugin)
    {
        string git = Path.Combine(plugin, ".git");

        // A submodule or worktree has a .git file pointing at the real folder
        if (File.Exists(git))
        {
            string link = ReadFile(git);

            if (link == null || !link.StartsWith("gitdir:", StringComparison.Ordinal))
                return "release";

            git = Path.GetFullPath(Path.Combine(plugin, link.Substring(7).Trim()));
        }

        return ReadFile(Path.Combine(git, "HEAD")) == "ref: refs/heads/dev" ? "dev" : "release";
    }

    private static void PullCore(string core, string branch)
    {
        string local = Environment.GetEnvironmentVariable(LocalCoreVariable);

        if (!string.IsNullOrEmpty(local))
        {
            Install(local, core, local, "local");
            return;
        }

        bool upToDate = IsAtLeast(ReadFile(Path.Combine(core, "version.txt")), CoreRequired);

        if (upToDate && ReadFile(Path.Combine(core, "branch.txt")) == branch)
            return;

        string url = CoreUrl + branch + ".zip";
        string temp = Path.Combine(Path.GetTempPath(), "PurrFanityCore-" + Guid.NewGuid().ToString("N"));
        byte[] data;

        Console.WriteLine("PurrFanity: downloading Core from " + url);

        try
        {
            data = Download(url);
        }
        catch (Exception exception)
        {
            throw new Exception("PurrFanity couldn't download Core from " + url + ": " + Innermost(exception).Message +
                ". The first build needs internet, after that Core stays in the plugin's Core folder.");
        }

        try
        {
            Directory.CreateDirectory(temp);

            string zip = Path.Combine(temp, "core.zip");
            File.WriteAllBytes(zip, data);
            Unzip(zip, temp);

            string[] folders = Directory.GetDirectories(temp);

            if (folders.Length != 1)
                throw new Exception("PurrFanity: " + url + " isn't PurrFanity Core");

            Install(folders[0], core, url, branch);
        }
        finally
        {
            if (Directory.Exists(temp))
                Directory.Delete(temp, true);
        }
    }

    // Copies the C++ filter and the word lists out of a PurrFanity-Core folder
    private static void Install(string repository, string core, string from, string branch)
    {
        string version = ReadVersion(Path.Combine(repository, "package.json"));
        string source = Path.Combine(repository, "Cpp~", "Source");
        string lists = Path.Combine(repository, "Runtime", "Resources", "PurrFanity", "WordLists");

        if (version == null || !Directory.Exists(source) || !Directory.Exists(lists))
            throw new Exception("PurrFanity: " + from + " isn't PurrFanity Core with the C++ filter (Core " + CoreRequired + " or newer)");

        if (!IsAtLeast(version, CoreRequired))
            throw new Exception("PurrFanity: Core " + version + " from " + from + " is too old, this plugin needs " + CoreRequired + " or newer");

        Mirror(source, Path.Combine(core, "Source"), "*.*");
        Mirror(lists, Path.Combine(core, "WordLists"), "*.txt");
        WriteIfChanged(Path.Combine(core, "version.txt"), version);
        WriteIfChanged(Path.Combine(core, "branch.txt"), branch);
    }

    // Makes to match from, writing only files that changed so nothing rebuilds for no reason
    private static void Mirror(string from, string to, string pattern)
    {
        Directory.CreateDirectory(to);

        foreach (string file in Directory.GetFiles(from, pattern, SearchOption.AllDirectories))
        {
            if (file.EndsWith(".meta", StringComparison.OrdinalIgnoreCase))
                continue;

            string target = Path.Combine(to, Path.GetRelativePath(from, file));
            Directory.CreateDirectory(Path.GetDirectoryName(target));

            byte[] bytes = File.ReadAllBytes(file);

            if (!File.Exists(target) || !Same(File.ReadAllBytes(target), bytes))
                File.WriteAllBytes(target, bytes);
        }

        foreach (string file in Directory.GetFiles(to, "*", SearchOption.AllDirectories))
        {
            if (!File.Exists(Path.Combine(from, Path.GetRelativePath(to, file))))
                File.Delete(file);
        }
    }

    private static bool Same(byte[] a, byte[] b)
    {
        if (a.Length != b.Length)
            return false;

        for (int i = 0; i < a.Length; i++)
        {
            if (a[i] != b[i])
                return false;
        }

        return true;
    }

    private static void WriteIfChanged(string path, string text)
    {
        if (ReadFile(path) != text)
            File.WriteAllText(path, text);
    }

    private static string ReadFile(string path)
    {
        return File.Exists(path) ? File.ReadAllText(path).Trim() : null;
    }

    // "version": "0.5.0" from package.json
    private static string ReadVersion(string path)
    {
        string text = ReadFile(path);

        if (text == null)
            return null;

        int key = text.IndexOf("\"version\"", StringComparison.Ordinal);
        int start = key >= 0 ? text.IndexOf('"', text.IndexOf(':', key) + 1) : -1;
        int end = start >= 0 ? text.IndexOf('"', start + 1) : -1;

        return end > start ? text.Substring(start + 1, end - start - 1) : null;
    }

    private static bool IsAtLeast(string version, string required)
    {
        if (version == null)
            return false;

        string[] have = version.Split('.');
        string[] need = required.Split('.');

        for (int i = 0; i < need.Length; i++)
        {
            int a = 0;
            int b = 0;

            if (i < have.Length)
                int.TryParse(have[i], out a);

            int.TryParse(need[i], out b);

            if (a != b)
                return a > b;
        }

        return true;
    }

    // Through reflection, Build.cs files only get a few of .NET's assemblies to compile against
    private static byte[] Download(string url)
    {
        System.Type type = System.Type.GetType("System.Net.Http.HttpClient, System.Net.Http", true);
        object client = Activator.CreateInstance(type);

        try
        {
            MethodInfo get = type.GetMethod("GetByteArrayAsync", new System.Type[] { typeof(string) });
            object task = get.Invoke(client, new object[] { url });
            return (byte[])task.GetType().GetProperty("Result").GetValue(task);
        }
        finally
        {
            ((IDisposable)client).Dispose();
        }
    }

    private static void Unzip(string zip, string folder)
    {
        System.Type type = System.Type.GetType("System.IO.Compression.ZipFile, System.IO.Compression.ZipFile", true);
        MethodInfo extract = type.GetMethod("ExtractToDirectory", new System.Type[] { typeof(string), typeof(string) });
        extract.Invoke(null, new object[] { zip, folder });
    }

    private static Exception Innermost(Exception exception)
    {
        while (exception.InnerException != null)
            exception = exception.InnerException;

        return exception;
    }
}
