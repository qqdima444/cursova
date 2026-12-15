#include "MainForm.h"
#include "SortingAlgorithms.h"

#include <new>
#include <string>
#include <vector>
#include <vcclr.h>

using namespace System;
using namespace System::ComponentModel;
using namespace System::Globalization;
using namespace System::IO;
using namespace System::Text;
using namespace System::Windows::Forms;

namespace
{
    std::wstring csvLine(const std::vector<std::wstring>& fields)
    {
        std::wstring line;
        for (std::size_t i = 0; i < fields.size(); ++i)
        {
            if (i > 0)
                line += L';';
            const auto& field = fields[i];
            if (field.find_first_of(L";\"\r\n") == std::wstring::npos)
            {
                line += field;
                continue;
            }

            line += L'"';
            for (wchar_t character : field)
            {
                if (character == L'"')
                    line += L'"';
                line += character;
            }
            line += L'"';
        }
        line += L"\r\n";
        return line;
    }
}

namespace SortingResearch
{
    ref struct SortRequest sealed
    {
        cli::array<int>^ source;
        int methodIndex;
        int pivotIndex;
        String^ methodName;
    };

    ref class QuickPivotBox sealed : public ComboBox
    {
    public:
        QuickPivotBox(ComboBox^ methods)
        {
            Name = L"cmbPivot";
            AccessibleName = L"Опорний елемент";
            DropDownStyle = ComboBoxStyle::DropDownList;
            Width = methods->Width;
            Items->Add(L"Перший");
            Items->Add(L"Середній");
            Items->Add(L"Останній");
            SelectedIndex = static_cast<int>(sorting::PivotPosition::Middle);

            EventHandler^ refresh = gcnew EventHandler(this, &QuickPivotBox::updateAvailability);
            methods->SelectedIndexChanged += refresh;
            methods->EnabledChanged += refresh;
            updateAvailability(methods, EventArgs::Empty);
        }

    private:
        void updateAvailability(Object^ sender, EventArgs^)
        {
            ComboBox^ methods = safe_cast<ComboBox^>(sender);
            Enabled = methods->Enabled &&
                methods->SelectedIndex == static_cast<int>(sorting::Method::Quick);
        }
    };

    ref class CsvExportButton sealed : public Button
    {
    public:
        CsvExportButton(DataGridView^ grid) : results(grid)
        {
            Name = L"btnExportCsv";
            Text = L"Експорт у CSV";
            AutoSize = true;
            UseVisualStyleBackColor = true;
        }

    protected:
        virtual void OnClick(EventArgs^ e) override
        {
            Button::OnClick(e);
            if (results->Rows->Count == 0)
            {
                MessageBox::Show(FindForm(), L"Спочатку виконайте сортування.", Text);
                return;
            }

            try
            {
                SaveFileDialog dialog;
                dialog.Title = L"Зберегти результати сортування";
                dialog.Filter = L"Файли CSV (*.csv)|*.csv";
                dialog.DefaultExt = L"csv";
                dialog.FileName = L"sorting_results.csv";
                dialog.OverwritePrompt = true;
                if (dialog.ShowDialog(FindForm()) == System::Windows::Forms::DialogResult::OK)
                    saveTable(dialog.FileName);
            }
            catch (Exception^ error)
            {
                MessageBox::Show(FindForm(), error->Message, L"Помилка експорту CSV",
                    MessageBoxButtons::OK, MessageBoxIcon::Error);
            }
        }

    private:
        DataGridView^ results;

        void writeRow(StreamWriter^ writer, DataGridViewRow^ row)
        {
            // Для заголовка беремо назви стовпців, для даних — текст клітинок.
            std::vector<std::wstring> fields;
            for each (DataGridViewColumn ^ column in results->Columns)
            {
                String^ text = row == nullptr ? column->HeaderText
                    : Convert::ToString(row->Cells[column->Index]->FormattedValue);
                cli::pin_ptr<const wchar_t> pinned = PtrToStringChars(text);
                const wchar_t* characters = pinned;
                fields.emplace_back(characters, static_cast<std::size_t>(text->Length));
            }
            const auto line = csvLine(fields);
            writer->Write(gcnew String(line.c_str(), 0, static_cast<int>(line.size())));
        }

        void saveTable(String^ destination)
        {
            const bool replaceExisting = File::Exists(destination);
            String^ temporary = Path::Combine(Path::GetDirectoryName(destination),
                String::Concat(Guid::NewGuid().ToString(L"N"), L".tmp"));
            FileStream^ stream = gcnew FileStream(temporary, FileMode::CreateNew,
                FileAccess::Write, FileShare::None);
            try
            {
                {
                    StreamWriter writer(stream, gcnew UTF8Encoding(true));
                    writeRow(% writer, nullptr);
                    for each (DataGridViewRow ^ row in results->Rows)
                        if (!row->IsNewRow)
                            writeRow(% writer, row);
                }
                // Готовий файл замінює попередній лише після запису всіх рядків.
                if (replaceExisting)
                    File::Replace(temporary, destination, nullptr);
                else
                    File::Move(temporary, destination);
            }
            finally
            {
                delete stream;
                File::Delete(temporary);
            }
        }
    };

    void MainForm::initializeSorting()
    {
        cmbMethod->DropDownStyle = ComboBoxStyle::DropDownList;
        cmbMethod->Items->Add(L"Вставками");
        cmbMethod->Items->Add(L"Злиттям");
        cmbMethod->Items->Add(L"Швидке");
        cmbMethod->Items->Add(L"Пірамідальне");
        cmbMethod->Items->Add(L"Підрахунком");
        cmbMethod->SelectedIndex = 0;

        Label^ pivotLabel = gcnew Label();
        pivotLabel->AutoSize = true;
        pivotLabel->Text = L"Опорний елемент";
        pivotLabel->Left = cmbMethod->Left;
        pivotLabel->Top = cmbMethod->Bottom + 14;
        cmbMethod->Parent->Controls->Add(pivotLabel);
        QuickPivotBox^ pivotBox = gcnew QuickPivotBox(cmbMethod);
        pivotBox->Left = pivotLabel->Right + 8;
        pivotBox->Top = pivotLabel->Top - 3;
        cmbMethod->Parent->Controls->Add(pivotBox);
        btnSort->Tag = pivotBox;

        gridResults->ReadOnly = true;
        gridResults->AllowUserToAddRows = false;
        gridResults->AllowUserToDeleteRows = false;
        gridResults->RowHeadersVisible = false;
        gridResults->AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::Fill;
        gridResults->Columns->Add(L"method", L"Метод");
        gridResults->Columns->Add(L"count", L"Елементів");
        gridResults->Columns->Add(L"elapsed", L"Час, мс");
        gridResults->Columns->Add(L"comparisons", L"Порівнянь");
        gridResults->Columns->Add(L"iterations", L"Ітерацій");
        gridResults->Columns->Add(L"preview", L"Перші 5 чисел");
        gridResults->Columns[L"elapsed"]->DefaultCellStyle->Format = L"F4";
        gridResults->Columns[L"elapsed"]->DefaultCellStyle->FormatProvider =
            CultureInfo::GetCultureInfo(L"uk-UA");
        gridResults->Columns[L"method"]->FillWeight = 145.0f;
        gridResults->Columns[L"count"]->FillWeight = 75.0f;
        gridResults->Columns[L"preview"]->FillWeight = 170.0f;

        CsvExportButton^ exportButton = gcnew CsvExportButton(gridResults);
        exportButton->Left = btnSort->Right + 12;
        exportButton->Top = btnSort->Top;
        btnSort->Parent->Controls->Add(exportButton);

        sortWorker = gcnew BackgroundWorker();
        sortWorker->DoWork += gcnew DoWorkEventHandler(this, &MainForm::calculateSorting);
        sortWorker->RunWorkerCompleted += gcnew RunWorkerCompletedEventHandler(
            this, &MainForm::finishSorting);
        btnSort->Click += gcnew EventHandler(this, &MainForm::startSorting);
        btnSort->Enabled = false;
    }

    void MainForm::startSorting(Object^, EventArgs^)
    {
        if (originalArray == nullptr || originalArray->Length == 0 || sortWorker->IsBusy)
            return;

        SortRequest^ request = gcnew SortRequest();
        request->source = originalArray;
        request->methodIndex = cmbMethod->SelectedIndex;
        request->methodName = cmbMethod->Text;
        QuickPivotBox^ pivotBox = safe_cast<QuickPivotBox^>(btnSort->Tag);
        request->pivotIndex = pivotBox->SelectedIndex;
        if (request->methodIndex == static_cast<int>(sorting::Method::Quick))
            request->methodName = String::Format(L"{0} ({1})", request->methodName,
                pivotBox->Text->ToLowerInvariant());

        btnLoadArray->Enabled = false;
        cmbMethod->Enabled = false;
        btnSort->Enabled = false;
        btnSort->Text = L"Сортування…";
        sortWorker->RunWorkerAsync(request);
    }

    void MainForm::calculateSorting(Object^, DoWorkEventArgs^ e)
    {
        SortRequest^ request = safe_cast<SortRequest^>(e->Argument);
        auto working = safe_cast<cli::array<int>^>(request->source->Clone());
        auto method = static_cast<sorting::Method>(request->methodIndex);
        auto pivotPosition = static_cast<sorting::PivotPosition>(request->pivotIndex);
        sorting::Metrics metrics{};

        try
        {
            // Закріплюємо копію в пам’яті на час виклику функції C++.
            cli::pin_ptr<int> first = &working[0];
            metrics = sorting::sortAndMeasure(first, working->Length, method, pivotPosition);
        }
        catch (const std::bad_alloc&)
        {
            throw gcnew OutOfMemoryException(L"Недостатньо пам’яті для сортування.");
        }

        int previewSize = Math::Min(5, working->Length);
        auto preview = gcnew cli::array<String^>(previewSize);
        for (int i = 0; i < previewSize; ++i)
            preview[i] = Convert::ToString(working[i]);
        String^ previewText = String::Concat(L"[", String::Join(L", ", preview), L"]");

        e->Result = gcnew cli::array<Object^> {
            request->methodName, working->Length, metrics.milliseconds,
                static_cast<UInt64>(metrics.comparisons), static_cast<UInt64>(metrics.iterations),
                previewText
        };
    }

    void MainForm::finishSorting(Object^, RunWorkerCompletedEventArgs^ e)
    {
        if (IsDisposed || Disposing)
            return;

        btnLoadArray->Enabled = true;
        cmbMethod->Enabled = true;
        btnSort->Enabled = true;
        btnSort->Text = L"Сортувати";

        if (e->Error != nullptr)
        {
            MessageBox::Show(this, e->Error->Message, L"Помилка сортування");
            return;
        }

        gridResults->Rows->Add(safe_cast<cli::array<Object^>^>(e->Result));
    }
}
