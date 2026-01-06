/**
 * Dataset Loader Implementation
 */

#include "dataset_loader.hpp"
#include <nlohmann/json.hpp>

#include <fstream>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <regex>

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace opensse_bench {

DatasetLoader::DatasetLoader() = default;
DatasetLoader::~DatasetLoader() = default;

bool DatasetLoader::load(const std::string& path) {
    path_ = path;
    
    if (!fs::exists(path)) {
        std::cerr << "Dataset path does not exist: " << path << "\n";
        return false;
    }
    
    // Try loading JSON first
    std::string json_path = path + "/dataset.json";
    if (fs::exists(json_path)) {
        int count = load_documents_json(json_path);
        if (count > 0) {
            std::cout << "Loaded " << count << " documents from JSON\n";
        }
    }
    
    // If no JSON, try text files
    if (documents_.empty()) {
        std::string docs_path = path + "/documents";
        if (fs::exists(docs_path)) {
            int count = load_documents_txt(docs_path);
            if (count > 0) {
                std::cout << "Loaded " << count << " documents from text files\n";
            }
        }
    }
    
    if (documents_.empty()) {
        std::cerr << "No documents loaded from: " << path << "\n";
        return false;
    }
    
    // Load keyword index if available
    std::string index_path = path + "/keyword_index.json";
    if (fs::exists(index_path)) {
        load_keyword_index(index_path);
    } else {
        build_keyword_index();
    }
    
    // Load test queries if available
    std::string queries_path = path + "/test_queries.json";
    if (fs::exists(queries_path)) {
        load_test_queries(queries_path);
    } else {
        // Create default test queries
        test_queries_ = {
            {"single", {"diabetes"}, "", 0, 0, "Common diagnosis"},
            {"single", {"COVID"}, "", 0, 0, "Specific diagnosis"},
            {"single", {"cardiology"}, "", 0, 0, "Department search"},
            {"single", {"insulin"}, "", 0, 0, "Treatment search"},
            {"single", {"nonexistent"}, "", 0, 0, "Non-matching keyword"}
        };
    }
    
    return true;
}

int DatasetLoader::load_documents_json(const std::string& json_path) {
    std::ifstream file(json_path);
    if (!file.is_open()) {
        return 0;
    }
    
    try {
        json data = json::parse(file);
        
        documents_.clear();
        doc_id_to_index_.clear();
        
        for (const auto& item : data) {
            Document doc;
            doc.doc_id = item.value("doc_id", 0);
            doc.patient_id = item.value("patient_id", "");
            doc.first_name = item.value("first_name", "");
            doc.last_name = item.value("last_name", "");
            doc.age = item.value("age", 0);
            doc.department = item.value("department", "");
            doc.admission_date = item.value("admission_date", "");
            doc.clinical_notes = item.value("clinical_notes", "");
            
            if (item.contains("diagnoses")) {
                for (const auto& d : item["diagnoses"]) {
                    doc.diagnoses.push_back(d.get<std::string>());
                }
            }
            
            if (item.contains("treatments")) {
                for (const auto& t : item["treatments"]) {
                    doc.treatments.push_back(t.get<std::string>());
                }
            }
            
            if (item.contains("keywords")) {
                for (const auto& k : item["keywords"]) {
                    doc.keywords.push_back(k.get<std::string>());
                }
            }
            
            // If no keywords field, build from other fields
            if (doc.keywords.empty()) {
                doc.keywords.insert(doc.keywords.end(), 
                    doc.diagnoses.begin(), doc.diagnoses.end());
                doc.keywords.insert(doc.keywords.end(), 
                    doc.treatments.begin(), doc.treatments.end());
                doc.keywords.push_back(doc.department);
            }
            
            doc_id_to_index_[doc.doc_id] = documents_.size();
            documents_.push_back(std::move(doc));
        }
        
        return static_cast<int>(documents_.size());
        
    } catch (const json::exception& e) {
        std::cerr << "JSON parse error: " << e.what() << "\n";
        return 0;
    }
}

int DatasetLoader::load_documents_txt(const std::string& docs_path) {
    documents_.clear();
    doc_id_to_index_.clear();
    
    std::regex doc_regex("doc_(\\d+)\\.txt");
    
    for (const auto& entry : fs::directory_iterator(docs_path)) {
        if (entry.path().extension() != ".txt") continue;
        
        std::string filename = entry.path().filename().string();
        std::smatch match;
        
        uint32_t doc_id = static_cast<uint32_t>(documents_.size());
        if (std::regex_match(filename, match, doc_regex)) {
            doc_id = std::stoul(match[1].str());
        }
        
        std::ifstream file(entry.path());
        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string content = buffer.str();
        
        Document doc;
        doc.doc_id = doc_id;
        doc.keywords = extract_keywords_from_text(content);
        doc.clinical_notes = content;
        
        // Parse other fields from content
        std::istringstream iss(content);
        std::string line;
        while (std::getline(iss, line)) {
            if (line.find("Patient ID:") == 0) {
                doc.patient_id = line.substr(12);
            } else if (line.find("Department:") == 0) {
                doc.department = line.substr(12);
            } else if (line.find("Age:") == 0) {
                doc.age = std::stoi(line.substr(5));
            }
        }
        
        doc_id_to_index_[doc.doc_id] = documents_.size();
        documents_.push_back(std::move(doc));
    }
    
    return static_cast<int>(documents_.size());
}

std::vector<std::string> DatasetLoader::extract_keywords_from_text(const std::string& content) {
    std::vector<std::string> keywords;
    
    std::istringstream iss(content);
    std::string line;
    
    while (std::getline(iss, line)) {
        std::string prefix;
        size_t start = std::string::npos;
        
        if (line.find("Keywords:") == 0) {
            start = 9;
        } else if (line.find("Diagnoses:") == 0) {
            start = 10;
        } else if (line.find("Treatments:") == 0) {
            start = 11;
        } else if (line.find("Department:") == 0) {
            start = 11;
        }
        
        if (start != std::string::npos && start < line.size()) {
            std::string value = line.substr(start);
            std::istringstream vss(value);
            std::string token;
            
            while (std::getline(vss, token, ',')) {
                // Trim whitespace
                token.erase(0, token.find_first_not_of(" \t"));
                token.erase(token.find_last_not_of(" \t") + 1);
                
                // Lowercase
                std::transform(token.begin(), token.end(), token.begin(), ::tolower);
                
                if (!token.empty()) {
                    keywords.push_back(token);
                }
            }
        }
    }
    
    return keywords;
}

int DatasetLoader::load_test_queries(const std::string& json_path) {
    std::ifstream file(json_path);
    if (!file.is_open()) {
        return 0;
    }
    
    try {
        json data = json::parse(file);
        test_queries_.clear();
        
        for (const auto& item : data) {
            TestQuery query;
            query.type = item.value("type", "single");
            query.description = item.value("description", "");
            query.field = item.value("field", "");
            query.min_value = item.value("min", 0);
            query.max_value = item.value("max", 0);
            
            if (item.contains("keywords")) {
                for (const auto& k : item["keywords"]) {
                    query.keywords.push_back(k.get<std::string>());
                }
            }
            
            if (item.contains("expected_results")) {
                query.expected_results = item["expected_results"].get<int>();
            }
            
            test_queries_.push_back(std::move(query));
        }
        
        return static_cast<int>(test_queries_.size());
        
    } catch (const json::exception& e) {
        std::cerr << "JSON parse error in test queries: " << e.what() << "\n";
        return 0;
    }
}

bool DatasetLoader::load_keyword_index(const std::string& json_path) {
    std::ifstream file(json_path);
    if (!file.is_open()) {
        return false;
    }
    
    try {
        json data = json::parse(file);
        keyword_index_.clear();
        
        for (auto& [keyword, doc_ids] : data.items()) {
            std::vector<uint32_t> ids;
            for (const auto& id : doc_ids) {
                ids.push_back(id.get<uint32_t>());
            }
            keyword_index_[keyword] = std::move(ids);
        }
        
        return true;
        
    } catch (const json::exception& e) {
        std::cerr << "JSON parse error in keyword index: " << e.what() << "\n";
        return false;
    }
}

void DatasetLoader::build_keyword_index() {
    keyword_index_.clear();
    
    for (const auto& doc : documents_) {
        for (const auto& keyword : doc.keywords) {
            std::string kw = keyword;
            std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
            keyword_index_[kw].push_back(doc.doc_id);
        }
    }
}

const Document* DatasetLoader::get_document(uint32_t doc_id) const {
    auto it = doc_id_to_index_.find(doc_id);
    if (it == doc_id_to_index_.end()) {
        return nullptr;
    }
    return &documents_[it->second];
}

std::vector<uint32_t> DatasetLoader::expected_results(const std::string& keyword) const {
    std::string kw = keyword;
    std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
    
    auto it = keyword_index_.find(kw);
    if (it == keyword_index_.end()) {
        return {};
    }
    return it->second;
}

std::vector<std::string> DatasetLoader::all_keywords() const {
    std::vector<std::string> keywords;
    keywords.reserve(keyword_index_.size());
    
    for (const auto& [kw, _] : keyword_index_) {
        keywords.push_back(kw);
    }
    
    return keywords;
}

int DatasetLoader::num_pairs() const {
    int total = 0;
    for (const auto& doc : documents_) {
        total += static_cast<int>(doc.keywords.size());
    }
    return total;
}

double DatasetLoader::avg_keywords_per_doc() const {
    if (documents_.empty()) return 0.0;
    return static_cast<double>(num_pairs()) / documents_.size();
}

} // namespace opensse_bench
