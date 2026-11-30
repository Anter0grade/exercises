// go mod init js_downloader
// go run js_downloader.go https://example.com

package main

import (
	"fmt"
	"io"
	"net/http"
	"net/url"
	"os"
	"path/filepath"
	"regexp"
	"strings"
	"sync"
	"time"
)

/*
extracts js file url's from the html:
	fetches webpage html using http get request 
	& uses regex to locate <script src="...">

resolves relative url's into absolute url's:
	uses go's net/url pckge to parse script references 
	& convert relative paths into absolute url's based on the target website

removes duplicate references:
	stores discovered url's in a go map to ensure each unique
	js url is processed once

downloads the discovered files concurrently using go goroutines:
	uses goroutines to download multiple js files simultaneously
	with a sync.WaitGroup to track when all downloads are complete 

Saves the downloaded files into a example.com_js directory:
	uses go's os & io packages to create the output directory 
	& write each downloaded response to a local file, handling filename
	conflicts automatically
*/

// extractScriptSources searches for <script src="..."> tags & normalizes url's
func extractScriptSources(html string, baseURL *url.URL) []string {
	re := regexp.MustCompile(`(?i)<script[^>]+src\s*=\s*["']([^"']+)["']`)
	matches := re.FindAllStringSubmatch(html, -1)

	uniqueMap := make(map[string]bool)
	var urls []string

	for _, match := range matches {
		if len(match) < 2 {
			continue
		}
		rawSrc := match[1]

		parsedScriptURL, err := url.Parse(rawSrc)
		if err != nil {
			continue
		}
		absoluteURL := baseURL.ResolveReference(parsedScriptURL).String()

		if !uniqueMap[absoluteURL] {
			uniqueMap[absoluteURL] = true
			urls = append(urls, absoluteURL)
		}
	}
	return urls
}

// downloadFile downloads an individual script and writes it to disk
func downloadFile(client *http.Client, fileURL string, outputDir string) {
	req, err := http.NewRequest("GET", fileURL, nil)
	if err != nil {
		fmt.Printf("[ERROR] %s: %v\n", fileURL, err)
		return
	}
	req.Header.Set("User-Agent", "Mozilla/5.0 GoDownloader")

	resp, err := client.Do(req)
	if err != nil {
		fmt.Printf("[FAIL] %s\n", fileURL)
		return
	}
	defer resp.Body.Close()

	if resp.StatusCode != http.StatusOK {
		fmt.Printf("HTTP Error: %d\n", resp.StatusCode)
		return
	}

	if resp.StatusCode != http.StatusOK {
		fmt.Printf("[HTTP %d] %s\n", resp.StatusCode, fileURL)
		return
	}

	u, err := url.Parse(fileURL)
	if err != nil {
		return
	}
	filename := filepath.Base(u.Path)
	if filename == "" || filename == "." || filename == "/" || !strings.HasSuffix(filename, ".js") {
		filename = fmt.Sprintf("script_%d.js", time.Now().UnixNano())
	}

	outPath := filepath.Join(outputDir, filename)
	counter := 1
	for fileExists(outPath) {
		ext := filepath.Ext(filename)
		name := strings.TrimSuffix(filename, ext)
		outPath = filepath.Join(outputDir, fmt.Sprintf("%s_%d%s", name, counter, ext))
		counter++
	}

	out, err := os.Create(outPath)
	if err != nil {
		fmt.Printf("[ERROR creating file] %s: %v\n", outPath, err)
		return
	}
	defer out.Close()

	_, err = io.Copy(out, resp.Body)
	if err != nil {
		fmt.Printf("[ERROR writing file] %s: %v\n", outPath, err)
		return
	}

	fmt.Printf("[SAVED] %s\n", filename)
}

func fileExists(path string) bool {
	_, err := os.Stat(path)
	return err == nil
}

func main() {
	// Check if a url argument was provided
	if len(os.Args) < 2 {
		fmt.Printf("Usage: %s <target-url>\n", os.Args[0])
		fmt.Println("Example: go run js_downloader.go https://example.com")
		os.Exit(1)
	}

	targetURL := os.Args[1]

	parsedBase, err := url.Parse(targetURL)
	if err != nil {
		fmt.Printf("Invalid URL: %v\n", err)
		return
	}

	outputDir := parsedBase.Hostname() + "_js"

	fmt.Printf("fetching html from: %s\n", targetURL)

	// fetch the main webpage
	client := &http.Client{Timeout: 15 * time.Second}
	req, err := http.NewRequest("GET", targetURL, nil)
	if err != nil {
		fmt.Printf("Error creating request: %v\n", err)
		return
	}
	req.Header.Set("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) GoDownloader")

	resp, err := client.Do(req)
	if err != nil {
		fmt.Printf("Error fetching URL: %v\n", err)
		return
	}
	defer resp.Body.Close()

	bodyBytes, err := io.ReadAll(resp.Body)
	if err != nil {
		fmt.Printf("Error reading response body: %v\n", err)
		return
	}
	htmlContent := string(bodyBytes)

	// parse script url's using std lib regex
	scriptURLs := extractScriptSources(htmlContent, parsedBase)
	if len(scriptURLs) == 0 {
		fmt.Println("No JavaScript files found in the static HTML.")
		return
	}

	fmt.Printf("Found %d unique JavaScript files. Downloading...\n", len(scriptURLs))

	// create output directory
	if err := os.MkdirAll(outputDir, 0755); err != nil {
		fmt.Printf("Error creating directory: %v\n", err)
		return
	}

	// download scripts concurrently
	var wg sync.WaitGroup
	for _, rawURL := range scriptURLs {
		wg.Add(1)
		go func(fileURL string) {
			defer wg.Done()
			downloadFile(client, fileURL, outputDir)
		}(rawURL)
	}
	wg.Wait()

	fmt.Printf("\nDone! Files saved to ./%s/\n", outputDir)
}