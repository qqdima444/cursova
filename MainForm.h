#pragma once

namespace SortingResearch {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;

	/// <summary>
	/// Summary for MainForm
	/// </summary>
	public ref class MainForm : public System::Windows::Forms::Form
	{
	private:
		cli::array<int>^ originalArray;

		System::ComponentModel::BackgroundWorker^ sortWorker;

		void initializeSorting();
		void startSorting(System::Object^ sender, System::EventArgs^ e);
		void calculateSorting(System::Object^ sender,
			System::ComponentModel::DoWorkEventArgs^ e);
		void finishSorting(System::Object^ sender,
			System::ComponentModel::RunWorkerCompletedEventArgs^ e);
	public:
		MainForm(void)
		{
			InitializeComponent();
			initializeSorting();
			//
			//TODO: Add the constructor code here
			//
		}

	protected:
		/// <summary>
		/// Clean up any resources being used.
		/// </summary>
		~MainForm()
		{
			if (components)
			{
				delete components;
			}
		}
	private: System::Windows::Forms::Button^ btnLoadArray;
	private: System::Windows::Forms::Label^ lblArrayInfo;
	private: System::Windows::Forms::ComboBox^ cmbMethod;
	private: System::Windows::Forms::Button^ btnSort;
	private: System::Windows::Forms::DataGridView^ gridResults;
	protected:


	protected:

	private:
		/// <summary>
		/// Required designer variable.
		/// </summary>
		System::ComponentModel::Container ^components;

#pragma region Windows Form Designer generated code
		/// <summary>
		/// Required method for Designer support - do not modify
		/// the contents of this method with the code editor.
		/// </summary>
		void InitializeComponent(void)
		{
			this->btnLoadArray = (gcnew System::Windows::Forms::Button());
			this->lblArrayInfo = (gcnew System::Windows::Forms::Label());
			this->cmbMethod = (gcnew System::Windows::Forms::ComboBox());
			this->btnSort = (gcnew System::Windows::Forms::Button());
			this->gridResults = (gcnew System::Windows::Forms::DataGridView());
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->gridResults))->BeginInit();
			this->SuspendLayout();
			// 
			// btnLoadArray
			// 
			this->btnLoadArray->AutoSize = true;
			this->btnLoadArray->Location = System::Drawing::Point(31, 44);
			this->btnLoadArray->Name = L"btnLoadArray";
			this->btnLoadArray->Size = System::Drawing::Size(148, 26);
			this->btnLoadArray->TabIndex = 0;
			this->btnLoadArray->Text = L"Завантажити масив";
			this->btnLoadArray->UseVisualStyleBackColor = true;
			this->btnLoadArray->Click += gcnew System::EventHandler(this, &MainForm::btnLoadArray_Click);
			// 
			// lblArrayInfo
			// 
			this->lblArrayInfo->AutoSize = true;
			this->lblArrayInfo->Location = System::Drawing::Point(20, 78);
			this->lblArrayInfo->Name = L"lblArrayInfo";
			this->lblArrayInfo->Size = System::Drawing::Size(179, 16);
			this->lblArrayInfo->TabIndex = 1;
			this->lblArrayInfo->Text = L"Масив ще не завантажено";
			// 
			// cmbMethod
			// 
			this->cmbMethod->FormattingEnabled = true;
			this->cmbMethod->Location = System::Drawing::Point(41, 106);
			this->cmbMethod->Name = L"cmbMethod";
			this->cmbMethod->Size = System::Drawing::Size(121, 24);
			this->cmbMethod->TabIndex = 2;
			// 
			// btnSort
			// 
			this->btnSort->AutoSize = true;
			this->btnSort->Location = System::Drawing::Point(285, 104);
			this->btnSort->Name = L"btnSort";
			this->btnSort->Size = System::Drawing::Size(88, 26);
			this->btnSort->TabIndex = 3;
			this->btnSort->Text = L"Сортувати";
			this->btnSort->UseVisualStyleBackColor = true;
			// 
			// gridResults
			// 
			this->gridResults->ColumnHeadersHeightSizeMode = System::Windows::Forms::DataGridViewColumnHeadersHeightSizeMode::AutoSize;
			this->gridResults->Location = System::Drawing::Point(12, 219);
			this->gridResults->Name = L"gridResults";
			this->gridResults->RowHeadersWidth = 51;
			this->gridResults->RowTemplate->Height = 24;
			this->gridResults->Size = System::Drawing::Size(958, 397);
			this->gridResults->TabIndex = 4;
			// 
			// MainForm
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(8, 16);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->ClientSize = System::Drawing::Size(982, 753);
			this->Controls->Add(this->gridResults);
			this->Controls->Add(this->btnSort);
			this->Controls->Add(this->cmbMethod);
			this->Controls->Add(this->lblArrayInfo);
			this->Controls->Add(this->btnLoadArray);
			this->Name = L"MainForm";
			this->Text = L"Дослідження алгоритмів сортування";
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->gridResults))->EndInit();
			this->ResumeLayout(false);
			this->PerformLayout();

		}
#pragma endregion
	private: System::Void btnLoadArray_Click(System::Object^ sender, System::EventArgs^ e) {
		using namespace System;
		using namespace System::IO;
		using namespace System::Collections::Generic;
		using namespace System::Windows::Forms;

		OpenFileDialog dialog;
		dialog.Title = L"Виберіть файл із цілими числами";
		dialog.Filter = L"Текстові файли (*.txt)|*.txt";

		if (dialog.ShowDialog(this) != System::Windows::Forms::DialogResult::OK)
			return;

		try
		{
			StreamReader reader(dialog.FileName);
			auto numbers = gcnew List<int>();
			auto separators = gcnew cli::array<Char> { L' ', L'\t' };
			String^ line;

			while ((line = reader.ReadLine()) != nullptr)
			{
				auto tokens = line->Split(separators, StringSplitOptions::RemoveEmptyEntries);

				for each (String ^ token in tokens)
				{
					int value;
					if (!Int32::TryParse(token, value))
					{
						MessageBox::Show(this,
							String::Format(L"Перевірте елемент №{0} у файлі («{1}»). Очікується ціле число.",
								numbers->Count + 1, token),
							L"Помилка у файлі");
						return;
					}
					numbers->Add(value);
				}
			}

			if (numbers->Count == 0)
			{
				MessageBox::Show(this, L"У вибраному файлі немає чисел.", L"Завантаження масиву");
				return;
			}

			originalArray = numbers->ToArray();
			btnSort->Enabled = true;
			lblArrayInfo->Text = String::Format(L"Кількість елементів — {0}", originalArray->Length);
		}
		catch (IOException^ error)
		{
			MessageBox::Show(this, error->Message, L"Помилка читання файлу");
		}
		catch (UnauthorizedAccessException^ error)
		{
			MessageBox::Show(this, error->Message, L"Немає доступу до файлу");
		}
	}
	};
}
